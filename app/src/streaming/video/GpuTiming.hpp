#pragma once

#include <cstdint>
#include <optional>

namespace selene::video {

// Selene: GPU time between two Switch GPU timestamps, in microseconds. The
// timer ticks at 614.4 MHz (deko3d's dkTimestampToNs: ns = ticks * 625 / 384).
// A read that went backwards or spans more than 100 ms is a stale or
// half-written report, not a frame: nullopt.
inline std::optional<uint64_t> gpuPassMicros(uint64_t startTicks, uint64_t endTicks) {
    if (endTicks <= startTicks)
        return std::nullopt;
    const uint64_t nanoseconds = (endTicks - startTicks) * 625 / 384;
    if (nanoseconds > 100'000'000)
        return std::nullopt;
    return nanoseconds / 1000;
}

// The GPU writes every frame's start and end over the last ones, and the CPU
// looks once per frame. When it always looks while the GPU is drawing, the
// start is one frame ahead of the end, so that end is paired with the start
// seen one look earlier.
class GpuPassTimer {
  public:
    std::optional<uint64_t> sample(uint64_t startTicks, uint64_t endTicks) {
        const bool running = endTicks < startTicks;
        std::optional<uint64_t> micros;
        if (!running)
            micros = gpuPassMicros(startTicks, endTicks);
        else if (m_running)
            micros = gpuPassMicros(m_start, endTicks);
        m_start = startTicks;
        m_running = running;
        return micros;
    }

  private:
    uint64_t m_start = 0;
    bool m_running = false;
};

} // namespace selene::video
