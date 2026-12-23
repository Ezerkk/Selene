#pragma once

// Selene: the stretch of time the stream statistics are counted over. It starts
// where the last one ended; starting at the next frame left one frame interval
// out, and a 60 fps stream read 62. Plain C++ for the host tests.

#include <cstdint>
#include <optional>

namespace selene::streaming {

class StatsWindow {
  public:
    // Call once per frame. The first call opens a window. Once it is lengthMs
    // long, returns how long it was and starts the next one at nowMs.
    std::optional<uint64_t> close(uint64_t nowMs, uint64_t lengthMs = 500) {
        if (!m_start) {
            m_start = nowMs;
            return std::nullopt;
        }
        const uint64_t elapsed = nowMs - *m_start;
        if (elapsed < lengthMs)
            return std::nullopt;
        m_start = nowMs;
        return elapsed;
    }

    void reset() { m_start.reset(); }

  private:
    std::optional<uint64_t> m_start;
};

// Average per frame since the stream started, counting the window that just
// closed. Without it the first reading is 0/0 ("nan") and the rest run late.
inline float sessionAverage(uint64_t earlierTotal, uint32_t earlierFrames,
                            uint64_t windowTotal, uint32_t windowFrames) {
    const uint64_t frames = static_cast<uint64_t>(earlierFrames) + windowFrames;
    if (frames == 0)
        return 0.0f;
    return static_cast<float>(static_cast<double>(earlierTotal + windowTotal) /
                              static_cast<double>(frames));
}

} // namespace selene::streaming
