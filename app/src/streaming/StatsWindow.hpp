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

} // namespace selene::streaming
