#pragma once

#include <algorithm>
#include <cstdint>

namespace selene::benchmark {

// Counts only the time the stream is actually on screen: ticks while paused
// (overlay open, HOME menu) add nothing, and one tick never adds more than
// kMaxStepMs, so a console that slept between ticks does not inflate the run.
class ActiveClock {
  public:
    static constexpr uint64_t kMaxStepMs = 500;

    void tick(uint64_t nowMs, bool paused) {
        if (m_hasReference && !paused && nowMs > m_lastMs)
            m_activeMs += std::min<uint64_t>(nowMs - m_lastMs, kMaxStepMs);
        m_lastMs = nowMs;
        m_hasReference = true;
    }

    [[nodiscard]] uint64_t activeMs() const { return m_activeMs; }

    void reset() {
        m_activeMs = 0;
        m_lastMs = 0;
        m_hasReference = false;
    }

  private:
    uint64_t m_activeMs = 0;
    uint64_t m_lastMs = 0;
    bool m_hasReference = false;
};

} // namespace selene::benchmark
