#pragma once

// Selene: decides, at every screen refresh, whether the stream shows the next
// frame, repeats the last one or throws an old one away. It holds no frames and
// takes the time from the caller, so the host tests run the real logic.
// Split out of AVFrameQueue (Moonlight-Switch, XITRIX).

#include <chrono>
#include <cstddef>

namespace selene::streaming {

class FramePacer {
  public:
    using TimePoint = std::chrono::steady_clock::time_point;

    struct Decision {
        bool show = false;          // take one frame after dropping `drop`
        size_t drop = 0;            // oldest frames to throw away first
        bool resync = false;        // playback jumped to the newest frames
        bool startupHold = false;   // still filling the first reserve
        bool scheduledHold = false; // normal repeat
        bool underflow = false;     // a visible fault, not a normal repeat
    };

    // reserve: frames kept waiting to absorb late ones. capacity: most frames
    // the queue may hold. presentOnArrival: show every frame as it comes (VRR).
    void configure(size_t reserve, size_t capacity, int streamFps, bool presentOnArrival);
    // End of stream: forget the rhythm, keep the configuration.
    void reset();
    void onArrival(TimePoint now);
    // The queue went over its capacity and trimmed itself to reserve() + 1.
    void onOverflow();
    Decision onDraw(size_t queued, TimePoint now);

    [[nodiscard]] size_t reserve() const { return m_reserve; }
    [[nodiscard]] double estimatedSourceFps() const { return m_estimatedSourceFps; }

  private:
    void measureDraw(TimePoint now);
    void resetArrivalRate();
    size_t framesDue(size_t queued);

    size_t m_reserve = 0;
    size_t m_capacity = 0;
    int m_streamFps = 0;
    bool m_presentOnArrival = false;

    std::chrono::nanoseconds m_sourceInterval{0};
    std::chrono::nanoseconds m_drawInterval{0};
    TimePoint m_lastDraw{};
    TimePoint m_arrivalWindowStart{};
    TimePoint m_lastArrival{};
    size_t m_arrivalWindowFrames = 0;
    size_t m_arrivalRateSamples = 0;
    double m_estimatedSourceFps = 0.0;
    double m_frameCredit = 0.0;
    bool m_drawClockStarted = false;
    bool m_arrivalClockStarted = false;
    bool m_startupBuffering = true;
    bool m_resyncNeeded = true;
};

} // namespace selene::streaming
