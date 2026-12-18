#pragma once

// Selene: how many frames wait in the queue to absorb late ones. Saved as
// XITRIX's "frames_queue_size" (reserve + 1). Plain C++ for the host tests.

#include <algorithm>
#include <cstddef>

namespace selene::streaming {

enum class LatencyMode : int { Stable = 0, Balanced = 1, Low = 2 };

// Selector position -> mode; anything unknown is Stable.
constexpr LatencyMode latencyModeFromInt(int selection) {
    return selection == 1 ? LatencyMode::Balanced : selection == 2 ? LatencyMode::Low : LatencyMode::Stable;
}

constexpr LatencyMode latencyModeFromQueueSize(int queueSize) {
    return queueSize <= 1 ? LatencyMode::Low : queueSize == 2 ? LatencyMode::Balanced : LatencyMode::Stable;
}

constexpr int queueSizeFor(LatencyMode mode) { return 3 - static_cast<int>(mode); }

// Frames kept in reserve for a queue size; sizes above 3 only add room for bursts.
constexpr size_t reserveForQueueSize(size_t queueSize) {
    return queueSize > 1 ? std::min<size_t>(queueSize - 1, 2) : 0;
}

// "stable", "balanced" or "low" (benchmark files).
constexpr const char* latencyModeName(LatencyMode mode) {
    return mode == LatencyMode::Low ? "low" : mode == LatencyMode::Balanced ? "balanced" : "stable";
}

} // namespace selene::streaming
