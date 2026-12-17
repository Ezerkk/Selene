// Portado do Artemis-Switch (antoinebou12), GPLv3.
#include "SwitchRuntimeMetadata.hpp"

#include "Settings.hpp"

#ifdef __SWITCH__
#include <switch.h>
#endif

namespace selene::benchmark {
#ifdef __SWITCH__
namespace {

uint32_t toMHz(u32 hz) { return static_cast<uint32_t>(hz / 1000000u); }

bool readClockRate(PcvModuleId moduleId, uint32_t& outMHz) {
    ClkrstSession session{};
    if (R_FAILED(clkrstOpenSession(&session, moduleId, 3)))
        return false;
    u32 hz = 0;
    const Result result = clkrstGetClockRate(&session, &hz);
    clkrstCloseSession(&session);
    if (R_FAILED(result))
        return false;
    outMHz = toMHz(hz);
    return true;
}

// Read-only: these clocks only annotate the benchmark. Selene never changes them.
void collectClockRates(SwitchRuntimeMetadata& metadata) {
    if (hosversionAtLeast(8, 0, 0)) {
        if (R_FAILED(clkrstInitialize()))
            return;
        readClockRate(PcvModuleId_CpuBus, metadata.cpuMHz);
        readClockRate(PcvModuleId_GPU, metadata.gpuMHz);
        readClockRate(PcvModuleId_EMC, metadata.memMHz);
        clkrstExit();
        return;
    }

    if (R_FAILED(pcvInitialize()))
        return;
    u32 hz = 0;
    if (R_SUCCEEDED(pcvGetClockRate(PcvModule_CpuBus, &hz)))
        metadata.cpuMHz = toMHz(hz);
    if (R_SUCCEEDED(pcvGetClockRate(PcvModule_GPU, &hz)))
        metadata.gpuMHz = toMHz(hz);
    if (R_SUCCEEDED(pcvGetClockRate(PcvModule_EMC, &hz)))
        metadata.memMHz = toMHz(hz);
    pcvExit();
}

} // namespace
#endif

SwitchRuntimeMetadata collectSwitchRuntimeMetadata() {
    SwitchRuntimeMetadata metadata;
    metadata.debugViewEnabled = Settings::instance().write_log();
    switch (Settings::instance().stream_stats_mode()) {
    case StreamStatsMode::COMPACT:
        metadata.statsOverlay = "compact";
        break;
    case StreamStatsMode::DETAILED:
        metadata.statsOverlay = "detailed";
        break;
    default:
        metadata.statsOverlay = "off";
        break;
    }

#ifdef __SWITCH__
    switch (appletGetOperationMode()) {
    case AppletOperationMode_Handheld:
        metadata.operationMode = "handheld";
        break;
    case AppletOperationMode_Console:
        metadata.operationMode = "docked";
        break;
    default:
        metadata.operationMode = "unknown";
        break;
    }

    if (R_SUCCEEDED(psmInitialize())) {
        u32 batteryPercent = 0;
        if (R_SUCCEEDED(psmGetBatteryChargePercentage(&batteryPercent)))
            metadata.batteryPercent = static_cast<int>(batteryPercent);
        PsmChargerType charger = PsmChargerType_Unconnected;
        if (R_SUCCEEDED(psmGetChargerType(&charger)))
            metadata.charging = charger != PsmChargerType_Unconnected;
        psmExit();
    }

    collectClockRates(metadata);
#endif
    return metadata;
}

} // namespace selene::benchmark
