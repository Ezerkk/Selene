// Portado do Artemis-Switch (antoinebou12), GPLv3.
// Adapted to the statistics Moonlight-Switch (XITRIX) exposes, plus RTT and Wi-Fi signal.
#pragma once

#include <cstddef>
#include <cstdint>

namespace selene::benchmark {

// One reading of the live stream, taken every 250 ms while a benchmark runs.
// Negative values mean "unknown" and are left out of the summary.
struct BenchmarkSample {
    uint64_t timestampMs = 0;
    // First sample after a pause: counters moved while paused, so deltas restart here.
    bool segmentStart = false;
    float hostFps = 0.0f;
    float receivedFps = 0.0f;
    float decodedFps = 0.0f;
    float renderedFps = 0.0f;
    float receiveMs = 0.0f;
    float decodeMs = 0.0f;
    float decoderDelayMs = 0.0f;
    float renderMs = 0.0f;
    float gpuRenderMs = 0.0f;
    float frameLatencyMs = -1.0f; // first packet to draw, averaged over a second
    float queueDepth = 0.0f;
    float queueTarget = 0.0f;
    float estimatedSourceFps = 0.0f;
    float rttMs = -1.0f;
    float rttVarianceMs = -1.0f;
    int wifiSignalBars = -1;
    uint64_t totalReceivedFrames = 0;
    uint64_t networkDroppedFrames = 0;
    uint64_t queueUnderflows = 0;
    uint64_t queueSkippedFrames = 0;
    uint64_t queueOverflowDrops = 0;
    uint64_t queuePacingSkips = 0;
    uint64_t queueResyncs = 0;
    uint64_t queueRepeatedFrames = 0;
};

struct DistributionSummary {
    double mean = 0.0;
    double median = 0.0;
    double p01 = 0.0; // low tail: "worst 1%" for FPS
    double p95 = 0.0;
    double p99 = 0.0;
    double min = 0.0;
    double max = 0.0;
};

struct BenchmarkSummary {
    size_t sampleCount = 0;
    double durationSeconds = 0.0;
    DistributionSummary hostFps;
    DistributionSummary receivedFps;
    DistributionSummary decodedFps;
    DistributionSummary renderedFps;
    DistributionSummary receiveMs;
    DistributionSummary decodeMs;
    DistributionSummary decoderDelayMs;
    DistributionSummary renderMs;
    DistributionSummary gpuRenderMs;
    // receive + decode + decoder delay + render, per sample.
    DistributionSummary clientProcessingMs;
    DistributionSummary frameLatencyMs;
    DistributionSummary queueDepth;
    DistributionSummary estimatedSourceFps;
    DistributionSummary rttMs;
    DistributionSummary rttVarianceMs;
    int wifiSignalMin = -1;
    double wifiSignalMean = -1.0;
    uint64_t receivedFrames = 0;
    uint64_t networkDroppedFrames = 0;
    double networkDropPercent = 0.0;
    uint64_t queueUnderflows = 0;
    uint64_t queueSkippedFrames = 0;
    uint64_t queueOverflowDrops = 0;
    uint64_t queuePacingSkips = 0;
    uint64_t queueResyncs = 0;
    uint64_t queueRepeatedFrames = 0; // normal when the host sends fewer frames than the screen shows
    double stabilityScore = 0.0;
};

} // namespace selene::benchmark
