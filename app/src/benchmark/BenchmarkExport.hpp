// Portado do Artemis-Switch (antoinebou12), GPLv3.
#pragma once

#include "BenchmarkTypes.hpp"
#include "SwitchRuntimeMetadata.hpp"

#include <string>

namespace selene::benchmark {

struct StreamProfile {
    int width = 0;
    int height = 0;
    int fps = 0;
    int bitrateKbps = 0;
    int packetSize = 0;
    std::string codec;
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
