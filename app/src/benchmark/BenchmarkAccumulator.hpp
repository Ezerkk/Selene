// Portado do Artemis-Switch (antoinebou12), GPLv3.
#pragma once

#include "BenchmarkTypes.hpp"

#include <vector>

namespace selene::benchmark {

class BenchmarkAccumulator {
  public:
    explicit BenchmarkAccumulator(int targetFps = 60);

    void reset();
    void addSample(const BenchmarkSample& sample);
    [[nodiscard]] bool empty() const;
    [[nodiscard]] size_t size() const;
    [[nodiscard]] BenchmarkSummary summarize() const;
    // True once the samples span at least `seconds` (first to last timestamp).
    [[nodiscard]] bool durationReached(double seconds) const;

    static DistributionSummary summarizeValues(std::vector<double> values);
    static double percentile(std::vector<double> values, double percentile01);
    // Difference of a monotonic counter; a counter that went back (reset) yields its new value.
    static uint64_t deltaCounter(uint64_t first, uint64_t last);
    // A step larger than this between two samples is a reset/wrap, not real frames.
    static constexpr uint64_t kMaxCounterStep = 10000;
    // The counter moves twice a second while frames arrive; still for longer than
    // this, the stream is stopped.
    static constexpr uint64_t kStoppedAfterMs = 1000;
    static double calculateStabilityScore(const BenchmarkSummary& summary, int targetFps);

  private:
    int m_targetFps;
    std::vector<BenchmarkSample> m_samples;
    uint64_t m_lastFrameChangeMs = 0; // when the received-frame counter last moved
};

} // namespace selene::benchmark
