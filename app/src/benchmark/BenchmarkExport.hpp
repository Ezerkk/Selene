// Portado do Artemis-Switch (antoinebou12), GPLv3.
#pragma once

#include "BenchmarkTypes.hpp"
#include "SwitchRuntimeMetadata.hpp"

#include <string>

namespace selene::benchmark {

// Selene: image filters chosen when the run started (schema 2 and later).
struct ImageSettings {
    std::string downscale = "bilinear"; // "bilinear", "smooth" or "sharp"
    bool upscaling = false;
    bool rcas = false;
    int rcasStrengthPercent = 0;
    bool dithering = false;
    int ditheringStrength = 0;
    bool colorRangeFull = false;
};

struct StreamProfile {
    int width = 0;
    int height = 0;
    int fps = 0;
    int bitrateKbps = 0;
    int packetSize = 0;
    std::string codec;
    // Last, so {w, h, fps, kbps, packet, codec} still initializes.
    ImageSettings image;
    std::string latencyMode = "stable"; // "stable", "balanced" or "low" (schema 3)
};

// Everything saved for one benchmark run. Holds no host name, address or game name.
struct BenchmarkRecord {
    std::string capturedAt; // local time, "YYYY-MM-DDTHH:MM:SS"
    std::string seleneVersion;
    StreamProfile profile;
    SwitchRuntimeMetadata runtime;
    BenchmarkSummary summary;
};

std::string toJson(const BenchmarkRecord& record);
std::string csvHeader();
std::string toCsvRow(const BenchmarkRecord& record);

} // namespace selene::benchmark
