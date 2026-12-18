#include "FramePacer.hpp"

#include <algorithm>

namespace selene::streaming {
namespace {

constexpr auto kArrivalRateWindow = std::chrono::milliseconds(250);
constexpr auto kArrivalRateResetGap = std::chrono::milliseconds(500);
constexpr double kArrivalRateSmoothing = 0.35;
constexpr double kOccupancyCorrectionPerFrame = 0.01;
constexpr double kMaximumOccupancyCorrection = 0.08;

} // namespace

void FramePacer::configure(size_t reserve, size_t capacity, int streamFps, bool presentOnArrival) {
    m_reserve = reserve;
    m_capacity = capacity;
    m_streamFps = streamFps;
    m_presentOnArrival = presentOnArrival;
    reset();
}

void FramePacer::reset() {
    m_drawClockStarted = false;
    m_drawInterval = std::chrono::nanoseconds::zero();
    resetArrivalRate();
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
    m_resyncNeeded = true;
}

FramePacer::Decision FramePacer::onDraw(size_t queued, TimePoint now) {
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
        m_resyncNeeded = false;
        m_frameCredit = 0.0;
        decision.resync = true;
        decision.show = true;
        return decision;
    }

    const size_t due = framesDue(queued);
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

size_t FramePacer::framesDue(size_t queued) {
    if (m_presentOnArrival) {
        // Native Vulkan/VRR presents on arrivals. A second local-clock gate
        // would delay an already-ready frame until another decoder wakeup.
        return 1;
    }

    if (m_arrivalRateSamples == 0 || m_sourceInterval <= std::chrono::nanoseconds::zero() ||
        m_drawInterval <= std::chrono::nanoseconds::zero()) {
        // During the short measurement warm-up, consume only above the jitter
        // reserve. This follows arrivals without assuming configured FPS is
        // the FPS the host is actually producing.
        return queued > m_reserve ? 1 : 0;
    }

    const double baseFramesPerDraw =
        static_cast<double>(m_drawInterval.count()) / static_cast<double>(m_sourceInterval.count());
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

void FramePacer::resetArrivalRate() {
    m_arrivalClockStarted = false;
    m_arrivalWindowFrames = 0;
    m_arrivalRateSamples = 0;
    m_estimatedSourceFps = 0.0;
    m_sourceInterval = std::chrono::nanoseconds::zero();
}

} // namespace selene::streaming
