#pragma once

#include <cstdint>
#include <optional>

namespace selene::video {

// Selene: GPU time between two Switch GPU timestamps, in microseconds. The
// timer ticks at 19.2 MHz (deko3d's dkTimestampToNs: ns = ticks * 625 / 384).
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

} // namespace selene::video
