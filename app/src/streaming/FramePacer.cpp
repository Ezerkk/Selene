#include "FramePacer.hpp"

#include <algorithm>

namespace selene::streaming {
namespace {

constexpr auto kArrivalRateWindow = std::chrono::milliseconds(250);
constexpr auto kArrivalRateResetGap = std::chrono::milliseconds(500);
constexpr double kArrivalRateSmoothing = 0.35;
constexpr double kOccupancyCorrectionPerFrame = 0.01;
constexpr double kMaximumOccupancyCorrection = 0.08;

// Selene: a source this close to the screen rate (54 to 61 fps at 60 Hz) shows
// one frame per refresh. The credit below hovers around 1 there, so it kept
// skipping one frame and repeating another, up to 70 times a minute.
constexpr double kSteadyMinimum = 0.90;
// Once steady it stays so down to here (48 fps). A game that does not hold 60 fps
// kept crossing a single limit, and each change of rule cost a freeze or a skip.
constexpr double kSteadyLeave = 0.80;
constexpr double kSteadyMaximum = 1.02;
constexpr size_t kRefillDraws = 6;   // low for 0.1 s: repeat once, the reserve grows back
// Drop one once the surplus adds up to this. Each refresh adds the square of the
// extra frames: one extra lasts 1 s, the burst after a Wi-Fi stall goes quickly.
constexpr size_t kSurplusLimit = 60;
// The longest the picture stands still while a newer frame is waiting. On a broken
// stream the reserve and the credit could keep that frame for a second or more.
constexpr auto kLongestHold = std::chrono::milliseconds(100);

} // namespace

void FramePacer::configure(size_t reserve, size_t capacity, int streamFps, Mode mode) {
    m_reserve = reserve;
    m_capacity = capacity;
    m_streamFps = streamFps;
    m_mode = mode;
    reset();
}

void FramePacer::setReserve(size_t reserve) {
    if (m_capacity > 0) {
        reserve = std::min(reserve, m_capacity - 1);
    }
    if (reserve < m_reserve) {
        // Jump to the new depth now; a larger reserve fills with a few repeats.
        m_resyncNeeded = true;
    }
    m_reserve = reserve;
    resetSteady();
}

void FramePacer::reset() {
    m_drawClockStarted = false;
    m_drawInterval = std::chrono::nanoseconds::zero();
    resetArrivalRate();
    resetSteady();
    m_frameCredit = 0.0;
    m_startupBuffering = true;
    m_resyncNeeded = true;
}

void FramePacer::onArrival(TimePoint now) {
    if (!m_arrivalClockStarted) {
        m_arrivalClockStarted = true;
        m_arrivalWindowStart = now;
        m_lastArrival = now;
        m_arrivalWindowFrames = 1;
        return;
    }

    if (now - m_lastArrival > kArrivalRateResetGap) {
        // Do not interpret a network pause or app suspension as a permanent
        // low source rate. Start a fresh window when frames resume.
        m_arrivalWindowStart = now;
        m_lastArrival = now;
        m_arrivalWindowFrames = 1;
        return;
    }

    m_lastArrival = now;
    m_arrivalWindowFrames++;
    const auto elapsed = now - m_arrivalWindowStart;
    if (elapsed < kArrivalRateWindow) {
        return;
    }

    if (m_arrivalWindowFrames > 1) {
        const double elapsedSeconds = std::chrono::duration<double>(elapsed).count();
        double sampleFps = static_cast<double>(m_arrivalWindowFrames - 1) / elapsedSeconds;
        const double maximumFps = m_streamFps > 0 ? static_cast<double>(m_streamFps) : 240.0;
        sampleFps = std::clamp(sampleFps, 1.0, maximumFps);

        if (m_arrivalRateSamples == 0) {
            m_estimatedSourceFps = sampleFps;
        } else {
            // The quarter-second sample ignores short decoder bursts. The EMA
            // follows sustained FPS changes without making network jitter a
            // new presentation cadence every window.
            m_estimatedSourceFps = m_estimatedSourceFps * (1.0 - kArrivalRateSmoothing) +
                                   sampleFps * kArrivalRateSmoothing;
        }
        m_arrivalRateSamples++;
        m_sourceInterval = std::chrono::nanoseconds(static_cast<int64_t>(1000000000.0 / m_estimatedSourceFps));
    }

    m_arrivalWindowStart = now;
    m_arrivalWindowFrames = 1;
}

void FramePacer::onOverflow() {
    resetArrivalRate();
    resetSteady();
    m_resyncNeeded = true;
}

FramePacer::Decision FramePacer::onDraw(size_t queued, TimePoint now) {
    auto decision = decide(queued, now);
    if (queued == 0 || decision.startupHold || decision.resync) {
        m_catchUp = false;
    } else if (m_mode == Mode::Steady && !decision.show && now - m_lastShow >= kLongestHold) {
        if (!m_catchUp) {
            // The gaps made the source look slow, which would hold the next frames too.
            resetArrivalRate();
        }
        m_catchUp = true;
    }
    if (m_catchUp && !decision.show) {
        decision = {};
        decision.show = true;
        m_frameCredit = 0.0;
        resetSteady();
    }
    if (decision.show) {
        m_lastShow = now;
    }
    return decision;
}

FramePacer::Decision FramePacer::decide(size_t queued, TimePoint now) {
    Decision decision;
    measureDraw(now);

    if (m_startupBuffering) {
        if (queued <= m_reserve) {
            decision.startupHold = true;
            return decision;
        }
        // Establish a small jitter reserve once at startup. Rebuilding the
        // whole reserve after every ordinary miss batches a variable-rate
        // source into visible freeze-and-catch-up cycles.
        m_startupBuffering = false;
        m_frameCredit = 0.0;
        m_resyncNeeded = true;
    }

    const bool backlogResync = m_capacity > 0 && queued >= m_capacity;
    if ((m_resyncNeeded || backlogResync) && queued > 0) {
        // Resume immediately after a real miss. If latency has reached the
        // hard limit, discard the stale backlog once instead of repeatedly
        // overflowing the oldest frame while playback remains frozen.
        if (queued > m_reserve + 1) {
            decision.drop = queued - (m_reserve + 1);
        }
        if (backlogResync) {
            resetArrivalRate();
        }
        resetSteady();
        m_resyncNeeded = false;
        m_frameCredit = 0.0;
        decision.resync = true;
        decision.show = true;
        return decision;
    }

    const double framesPerDraw = sourceFramesPerDraw();
    const double steadyFrom = m_steady ? kSteadyLeave : kSteadyMinimum;
    m_steady = m_mode == Mode::Steady && framesPerDraw >= steadyFrom && framesPerDraw <= kSteadyMaximum;
    if (m_steady) {
        return steadyDraw(queued);
    }
    resetSteady();

    const size_t due = framesDue(queued, framesPerDraw);
    if (due == 0) {
        decision.scheduledHold = true;
        return decision;
    }

    if (queued == 0) {
        decision.underflow = true;
        m_frameCredit = 0.0;
        m_resyncNeeded = true;
        // The measured cadence may now be too high because the host FPS fell.
        // Relearn it from fresh arrivals while occupancy pacing protects the
        // jitter reserve, rather than causing repeated underflow/resume cycles.
        resetArrivalRate();
        return decision;
    }

    decision.show = true;
    decision.drop = std::min(queued, due) - 1;
    return decision;
}

FramePacer::Decision FramePacer::steadyDraw(size_t queued) {
    Decision decision;
    m_frameCredit = 0.0;
    m_lowDraws = queued <= m_reserve ? m_lowDraws + 1 : 0;
    const size_t extra = queued > m_reserve + 1 ? queued - (m_reserve + 1) : 0;
    m_surplus = extra > 0 ? m_surplus + extra * extra : 0;

    if (queued == 0 || m_lowDraws >= kRefillDraws) {
        m_lowDraws = 0;
        m_surplus = 0;
        // A source under 60 fps needs a repeat now and then. Two in a row are
        // a freeze, counted once however long it lasts.
        m_repeatsInRow++;
        decision.underflow = m_repeatsInRow == 2;
        decision.scheduledHold = !decision.underflow;
        return decision;
    }

    if (m_surplus >= kSurplusLimit) {
        m_surplus = 0;
        decision.drop = 1;
    }
    m_repeatsInRow = 0;
    decision.show = true;
    return decision;
}

double FramePacer::sourceFramesPerDraw() const {
    if (m_arrivalRateSamples == 0 || m_sourceInterval <= std::chrono::nanoseconds::zero() ||
        m_drawInterval <= std::chrono::nanoseconds::zero()) {
        return 0.0;
    }
    return static_cast<double>(m_drawInterval.count()) / static_cast<double>(m_sourceInterval.count());
}

size_t FramePacer::framesDue(size_t queued, double baseFramesPerDraw) {
    if (m_mode == Mode::OnArrival) {
        // Native Vulkan/VRR presents on arrivals. A second local-clock gate
        // would delay an already-ready frame until another decoder wakeup.
        return 1;
    }

    if (baseFramesPerDraw <= 0.0) {
        // During the short measurement warm-up, consume only above the jitter
        // reserve. This follows arrivals without assuming configured FPS is
        // the FPS the host is actually producing.
        return queued > m_reserve ? 1 : 0;
    }

    const double desiredDepth = static_cast<double>(m_reserve + 1);
    const double depthError = static_cast<double>(queued) - desiredDepth;
    const double occupancyCorrection = std::clamp(depthError * kOccupancyCorrectionPerFrame,
                                                  -kMaximumOccupancyCorrection, kMaximumOccupancyCorrection);
    const double framesPerDraw = std::max(0.0, baseFramesPerDraw + occupancyCorrection);

    if (baseFramesPerDraw >= 0.98 && baseFramesPerDraw <= 1.02 && depthError == 0.0) {
        m_frameCredit = 0.0;
        return 1;
    }

    m_frameCredit += framesPerDraw;
    const auto wholeFrames = static_cast<size_t>(m_frameCredit);
    m_frameCredit -= static_cast<double>(wholeFrames);
    return std::min(wholeFrames, m_capacity);
}

void FramePacer::measureDraw(TimePoint now) {
    if (!m_drawClockStarted) {
        m_lastDraw = now;
        m_drawClockStarted = true;
        return;
    }

    const auto drawInterval = std::chrono::duration_cast<std::chrono::nanoseconds>(now - m_lastDraw);
    m_lastDraw = now;

    // App suspension and debugger pauses must not turn into a large burst
    // of overdue video frames when drawing resumes.
    if (drawInterval <= std::chrono::nanoseconds::zero() || drawInterval > std::chrono::milliseconds(250)) {
        m_drawInterval = std::chrono::nanoseconds::zero();
        m_frameCredit = 0.0;
        m_resyncNeeded = true;
    } else if (m_drawInterval == std::chrono::nanoseconds::zero()) {
        m_drawInterval = drawInterval;
    } else {
        m_drawInterval = (m_drawInterval * 15 + drawInterval) / 16;
    }
}

void FramePacer::resetSteady() {
    m_lowDraws = 0;
    m_surplus = 0;
    m_repeatsInRow = 0;
}

void FramePacer::resetArrivalRate() {
    m_steady = false;
    m_arrivalClockStarted = false;
    m_arrivalWindowFrames = 0;
    m_arrivalRateSamples = 0;
    m_estimatedSourceFps = 0.0;
    m_sourceInterval = std::chrono::nanoseconds::zero();
}

} // namespace selene::streaming
