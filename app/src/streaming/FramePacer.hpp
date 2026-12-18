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

    enum class Mode {
        Steady,    // one frame per refresh while the source is close to the screen rate
        Credit,    // XITRIX's control at every rate
        OnArrival, // every frame as it comes (Switch 2 with VRR)
    };

    // reserve: frames kept waiting to absorb late ones.
    // capacity: most frames the queue may hold.
    void configure(size_t reserve, size_t capacity, int streamFps, Mode mode);
    // Changes the reserve while playing, at most capacity - 1.
    void setReserve(size_t reserve);
    // End of stream: forget the rhythm, keep the configuration.
    void reset();
    void onArrival(TimePoint now);
    // The queue went over its capacity and trimmed itself to reserve() + 1.
    void onOverflow();
    Decision onDraw(size_t queued, TimePoint now);

    [[nodiscard]] size_t reserve() const { return m_reserve; }
    [[nodiscard]] double estimatedSourceFps() const { return m_estimatedSourceFps; }

  private:
    Decision decide(size_t queued, TimePoint now);
    void measureDraw(TimePoint now);
    void resetArrivalRate();
    void resetSteady();
    // Stream frames per screen refresh, 0 while the rhythm is unknown.
    [[nodiscard]] double sourceFramesPerDraw() const;
    Decision steadyDraw(size_t queued);
    size_t framesDue(size_t queued, double baseFramesPerDraw);

    size_t m_reserve = 0;
    size_t m_capacity = 0;
    int m_streamFps = 0;
    Mode m_mode = Mode::Steady;

    std::chrono::nanoseconds m_sourceInterval{0};
    std::chrono::nanoseconds m_drawInterval{0};
    TimePoint m_lastDraw{};
    TimePoint m_lastShow{};
    TimePoint m_arrivalWindowStart{};
    TimePoint m_lastArrival{};
    size_t m_arrivalWindowFrames = 0;
    size_t m_arrivalRateSamples = 0;
    double m_estimatedSourceFps = 0.0;
    double m_frameCredit = 0.0;
    bool m_catchUp = false;    // the picture stood still: show what waited, one frame per refresh
    bool m_steady = false;     // the last refresh used the steady rule
    size_t m_lowDraws = 0;     // refreshes in a row with the queue at or under the reserve
    size_t m_surplus = 0;      // grows while more than one frame sits over it
    size_t m_repeatsInRow = 0;
    bool m_drawClockStarted = false;
    bool m_arrivalClockStarted = false;
    bool m_startupBuffering = true;
    bool m_resyncNeeded = true;
};

} // namespace selene::streaming
