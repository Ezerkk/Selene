// Portado do Artemis-Switch (antoinebou12), GPLv3.
#include "BenchmarkAccumulator.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace selene::benchmark {
namespace {

// Collects finite values; with skipNegative, negative values ("unknown") are left out.
template <typename Getter>
std::vector<double> collect(const std::vector<BenchmarkSample>& samples, Getter getter,
                            bool skipNegative = false) {
    std::vector<double> values;
    values.reserve(samples.size());
    for (const auto& sample : samples) {
        const double value = static_cast<double>(getter(sample));
        if (!std::isfinite(value) || (skipNegative && value < 0.0))
            continue;
        values.push_back(value);
    }
    return values;
}

// Sums the counter over consecutive samples of the same segment. Steps across a
// pause (segmentStart) and implausible jumps (wrap after a reconnect) add nothing.
template <typename Getter>
uint64_t segmentedDelta(const std::vector<BenchmarkSample>& samples, Getter getter) {
    uint64_t total = 0;
    for (size_t i = 1; i < samples.size(); ++i) {
        if (samples[i].segmentStart)
            continue;
        const uint64_t step =
            BenchmarkAccumulator::deltaCounter(getter(samples[i - 1]), getter(samples[i]));
        if (step <= BenchmarkAccumulator::kMaxCounterStep)
            total += step;
    }
    return total;
}

} // namespace

BenchmarkAccumulator::BenchmarkAccumulator(int targetFps) : m_targetFps(std::max(targetFps, 1)) {}

void BenchmarkAccumulator::reset() { m_samples.clear(); }

void BenchmarkAccumulator::addSample(const BenchmarkSample& sample) {
    if (m_samples.empty() || sample.segmentStart ||
        sample.totalReceivedFrames != m_samples.back().totalReceivedFrames)
        m_lastFrameChangeMs = sample.timestampMs;
    m_samples.push_back(sample);

    // The decoder works out its FPS when a frame arrives, so while the stream is
    // stopped it keeps showing the last value. A counter at 0 is not known.
    if (sample.totalReceivedFrames > 0 && sample.timestampMs > m_lastFrameChangeMs + kStoppedAfterMs) {
        auto& stopped = m_samples.back();
        stopped.hostFps = stopped.receivedFps = stopped.decodedFps = 0.0f;
    }
}

bool BenchmarkAccumulator::empty() const { return m_samples.empty(); }

size_t BenchmarkAccumulator::size() const { return m_samples.size(); }

bool BenchmarkAccumulator::durationReached(double seconds) const {
    if (m_samples.empty())
        return false;
    const auto first = m_samples.front().timestampMs;
    const auto last = m_samples.back().timestampMs;
    if (last < first)
        return false;
    return static_cast<double>(last - first) + 1.0 >= seconds * 1000.0;
}

uint64_t BenchmarkAccumulator::deltaCounter(uint64_t first, uint64_t last) {
    return last >= first ? last - first : last;
}

double BenchmarkAccumulator::percentile(std::vector<double> values, double percentile01) {
    if (values.empty())
        return 0.0;
    percentile01 = std::clamp(percentile01, 0.0, 1.0);
    std::sort(values.begin(), values.end());
    if (values.size() == 1)
        return values.front();

    const double index = percentile01 * static_cast<double>(values.size() - 1);
    const auto lower = static_cast<size_t>(std::floor(index));
    const auto upper = static_cast<size_t>(std::ceil(index));
    if (lower == upper)
        return values[lower];

    const double weight = index - static_cast<double>(lower);
    return values[lower] * (1.0 - weight) + values[upper] * weight;
}

DistributionSummary BenchmarkAccumulator::summarizeValues(std::vector<double> values) {
    DistributionSummary result;
    if (values.empty())
        return result;

    const auto [minIt, maxIt] = std::minmax_element(values.begin(), values.end());
    result.min = *minIt;
    result.max = *maxIt;
    result.mean = std::accumulate(values.begin(), values.end(), 0.0) / static_cast<double>(values.size());
    result.p01 = percentile(values, 0.01);
    result.median = percentile(values, 0.50);
    result.p95 = percentile(values, 0.95);
    result.p99 = percentile(values, 0.99);
    return result;
}

BenchmarkSummary BenchmarkAccumulator::summarize() const {
    BenchmarkSummary result;
    result.sampleCount = m_samples.size();
    if (m_samples.empty())
        return result;

    const auto& s = m_samples;
    result.hostFps = summarizeValues(collect(s, [](const auto& x) { return x.hostFps; }));
    result.receivedFps = summarizeValues(collect(s, [](const auto& x) { return x.receivedFps; }));
    result.decodedFps = summarizeValues(collect(s, [](const auto& x) { return x.decodedFps; }));
    result.renderedFps = summarizeValues(collect(s, [](const auto& x) { return x.renderedFps; }));
    result.receiveMs = summarizeValues(collect(s, [](const auto& x) { return x.receiveMs; }));
    result.decodeMs = summarizeValues(collect(s, [](const auto& x) { return x.decodeMs; }));
    result.decoderDelayMs = summarizeValues(collect(s, [](const auto& x) { return x.decoderDelayMs; }));
    result.renderMs = summarizeValues(collect(s, [](const auto& x) { return x.renderMs; }));
    result.gpuRenderMs = summarizeValues(collect(s, [](const auto& x) { return x.gpuRenderMs; }));
    result.clientProcessingMs = summarizeValues(collect(s, [](const auto& x) {
        return static_cast<double>(x.receiveMs) + x.decodeMs + x.decoderDelayMs + x.renderMs;
    }));
    result.frameLatencyMs = summarizeValues(collect(s, [](const auto& x) { return x.frameLatencyMs; }, true));
    result.queueDepth = summarizeValues(collect(s, [](const auto& x) { return x.queueDepth; }));
    result.estimatedSourceFps = summarizeValues(collect(s, [](const auto& x) { return x.estimatedSourceFps; }));
    result.rttMs = summarizeValues(collect(s, [](const auto& x) { return x.rttMs; }, true));
    result.rttVarianceMs = summarizeValues(collect(s, [](const auto& x) { return x.rttVarianceMs; }, true));

    const auto wifi = collect(s, [](const auto& x) { return x.wifiSignalBars; }, true);
    if (!wifi.empty()) {
        result.wifiSignalMin = static_cast<int>(*std::min_element(wifi.begin(), wifi.end()));
        result.wifiSignalMean = std::accumulate(wifi.begin(), wifi.end(), 0.0) / static_cast<double>(wifi.size());
    }

    const auto& first = s.front();
    const auto& last = s.back();
    if (last.timestampMs >= first.timestampMs)
        result.durationSeconds = static_cast<double>(last.timestampMs - first.timestampMs) / 1000.0;

    result.receivedFrames = segmentedDelta(s, [](const auto& x) { return x.totalReceivedFrames; });
    result.networkDroppedFrames = segmentedDelta(s, [](const auto& x) { return x.networkDroppedFrames; });
    const uint64_t networkTotal = result.receivedFrames + result.networkDroppedFrames;
    if (networkTotal > 0)
        result.networkDropPercent =
            static_cast<double>(result.networkDroppedFrames) * 100.0 / static_cast<double>(networkTotal);

    result.queueUnderflows = segmentedDelta(s, [](const auto& x) { return x.queueUnderflows; });
    result.queueSkippedFrames = segmentedDelta(s, [](const auto& x) { return x.queueSkippedFrames; });
    result.queueOverflowDrops = segmentedDelta(s, [](const auto& x) { return x.queueOverflowDrops; });
    result.queuePacingSkips = segmentedDelta(s, [](const auto& x) { return x.queuePacingSkips; });
    result.queueResyncs = segmentedDelta(s, [](const auto& x) { return x.queueResyncs; });
    result.queueRepeatedFrames = segmentedDelta(s, [](const auto& x) { return x.queueRepeatedFrames; });
    result.stabilityScore = calculateStabilityScore(result, m_targetFps);
    return result;
}

double BenchmarkAccumulator::calculateStabilityScore(const BenchmarkSummary& summary, int targetFps) {
    if (summary.sampleCount == 0 || targetFps <= 0)
        return 0.0;

    double score = 100.0;
    const double fpsRatio = summary.renderedFps.mean / static_cast<double>(targetFps);
    if (fpsRatio < 0.995)
        score -= std::min(35.0, (0.995 - fpsRatio) * 140.0);

    score -= std::min(45.0, summary.networkDropPercent * 25.0);

    const double frameBudgetMs = 1000.0 / static_cast<double>(targetFps);
    const double p99Ratio = summary.clientProcessingMs.p99 / frameBudgetMs;
    if (p99Ratio > 0.55)
        score -= std::min(20.0, (p99Ratio - 0.55) * 30.0);

    // In XITRIX's queue, skipped frames already include overflow drops and pacing skips.
    const uint64_t queueFaults = summary.queueUnderflows + summary.queueSkippedFrames + summary.queueResyncs;
    score -= std::min(15.0, static_cast<double>(queueFaults) * 0.75);

    return std::clamp(score, 0.0, 100.0);
}

} // namespace selene::benchmark
