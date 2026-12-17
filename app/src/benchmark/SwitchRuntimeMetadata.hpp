// Portado do Artemis-Switch (antoinebou12), GPLv3.
#pragma once

#include <cstdint>
#include <string>

namespace selene::benchmark {

// Console state recorded with a benchmark. Clocks are only ever read, never set.
struct SwitchRuntimeMetadata {
    std::string operationMode = "unknown"; // "handheld", "docked" or "unknown"
    int batteryPercent = -1;
    bool charging = false;
    uint32_t cpuMHz = 0;
    uint32_t gpuMHz = 0;
    uint32_t memMHz = 0;
    bool debugViewEnabled = false;
    std::string statsOverlay = "off"; // "off", "compact" or "detailed"
};

SwitchRuntimeMetadata collectSwitchRuntimeMetadata();

} // namespace selene::benchmark
