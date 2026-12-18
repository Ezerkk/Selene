#include "benchmark/BenchmarkAccumulator.hpp"
#include "test_main.hpp"

#include <algorithm>
#include <vector>

using namespace selene::benchmark;
using selene_test::expect;
using selene_test::near;

namespace {
BenchmarkSample perfectSample(uint64_t timestampMs) {
    BenchmarkSample s;
    s.timestampMs = timestampMs;
    s.hostFps = s.receivedFps = s.decodedFps = s.renderedFps = 60.0f;
    s.receiveMs = 2.0f;
    s.decodeMs = 2.0f;
    s.decoderDelayMs = 0.0f;
    s.renderMs = 1.0f;
    return s;
}

BenchmarkAccumulator filled(size_t count) {
    BenchmarkAccumulator acc(60);
    for (size_t i = 0; i < count; ++i)
        acc.addSample(perfectSample(1000 + i * 250));
    return acc;
}

void percentiles() {
    near(BenchmarkAccumulator::percentile({10, 20, 30, 40}, 0.5), 25.0, 1e-9, "median of 4 values interpolates");
    near(BenchmarkAccumulator::percentile({}, 0.99), 0.0, 1e-9, "percentile of nothing is 0");

    const auto d = BenchmarkAccumulator::summarizeValues({1, 2, 3});
    near(d.mean, 2.0, 1e-9, "mean");
    near(d.median, 2.0, 1e-9, "median");
    near(d.min, 1.0, 1e-9, "min");
    near(d.max, 3.0, 1e-9, "max");
}

void duration() {
    const auto full = filled(241);
    near(full.summarize().durationSeconds, 60.0, 1e-9, "241 samples at 250 ms span 60 s");
    expect(full.durationReached(60.0), "60 s reached with 241 samples");
    expect(!filled(240).durationReached(60.0), "60 s not reached with 240 samples");
    expect(!BenchmarkAccumulator(60).durationReached(60.0), "empty accumulator never reaches duration");
}

void counters() {
    BenchmarkAccumulator acc(60);
    auto a = perfectSample(0);
    a.totalReceivedFrames = 1000;
    a.networkDroppedFrames = 3;
    auto b = perfectSample(60000);
    b.totalReceivedFrames = 4600;
    b.networkDroppedFrames = 9;
    acc.addSample(a);
    acc.addSample(b);
    const auto s = acc.summarize();
    expect(s.networkDroppedFrames == 6, "dropped frames are a delta");
    expect(s.receivedFrames == 3600, "received frames are a delta");
    near(s.networkDropPercent, 6.0 * 100.0 / 3606.0, 1e-9, "drop percent over received + dropped");

    expect(BenchmarkAccumulator::deltaCounter(500, 20) == 20, "counter reset yields the new value, not an underflow");
    expect(BenchmarkAccumulator::deltaCounter(20, 500) == 480, "counter delta");
}

void unknownValuesAreSkipped() {
    BenchmarkAccumulator acc(60);
    auto a = perfectSample(0);
    a.rttMs = 4.0f;
    a.wifiSignalBars = 3;
    auto b = perfectSample(250);
    b.rttMs = -1.0f;
    b.wifiSignalBars = -1;
    acc.addSample(a);
    acc.addSample(b);
    const auto s = acc.summarize();
    near(s.rttMs.mean, 4.0, 1e-9, "unknown RTT does not enter the distribution");
    expect(s.wifiSignalMin == 3, "unknown Wi-Fi signal does not lower the minimum");
    near(s.wifiSignalMean, 3.0, 1e-9, "unknown Wi-Fi signal does not lower the mean");

    a.frameLatencyMs = 30.0f; // the app has no reading in the first second
    BenchmarkAccumulator latency(60);
    latency.addSample(a);
    latency.addSample(b);
    near(latency.summarize().frameLatencyMs.mean, 30.0, 1e-9, "unknown frame latency does not enter the distribution");

    BenchmarkAccumulator none(60);
    none.addSample(b);
    const auto n = none.summarize();
    expect(n.wifiSignalMin == -1, "no known Wi-Fi signal stays unknown");
    near(n.rttMs.mean, 0.0, 1e-9, "no known RTT gives an empty distribution");
}

void stability() {
    near(filled(241).summarize().stabilityScore, 100.0, 1e-9, "perfect run scores 100");
    near(BenchmarkAccumulator::calculateStabilityScore(BenchmarkSummary{}, 60), 0.0, 1e-9, "no samples score 0");

    BenchmarkAccumulator lossy(60);
    auto a = perfectSample(0);
    a.totalReceivedFrames = 0;
    auto b = perfectSample(60000);
    b.totalReceivedFrames = 3600;
    b.networkDroppedFrames = 36;
    lossy.addSample(a);
    lossy.addSample(b);
    const double score = lossy.summarize().stabilityScore;
    expect(score < 100.0 && score > 50.0, "about 1% network loss costs points but is not a failure");
}

void pausesStartNewSegments() {
    // Counters that move while the run is paused (HOME, overlay) must not count.
    BenchmarkAccumulator acc(60);
    auto a = perfectSample(0);
    auto b = perfectSample(250);
    b.networkDroppedFrames = 2;
    b.queueSkippedFrames = 1;
    auto c = perfectSample(500); // first sample after a pause
    c.segmentStart = true;
    c.networkDroppedFrames = 500;
    c.queueSkippedFrames = 600;
    auto d = perfectSample(750);
    d.networkDroppedFrames = 503;
    d.queueSkippedFrames = 601;
    for (const auto& x : {a, b, c, d})
        acc.addSample(x);
    const auto s = acc.summarize();
    expect(s.networkDroppedFrames == 5, "network drops during a pause are left out");
    expect(s.queueSkippedFrames == 2, "queue skips during a pause are left out");
}

void implausibleJumpIsAReset() {
    // A decoder frame counter that wrapped after a reconnect must not count as billions of drops.
    BenchmarkAccumulator acc(60);
    auto a = perfectSample(0);
    a.totalReceivedFrames = 100;
    auto b = perfectSample(250);
    b.totalReceivedFrames = 115;
    auto c = perfectSample(500);
    c.totalReceivedFrames = 130;
    c.networkDroppedFrames = 4294967000ull;
    auto d = perfectSample(750);
    d.totalReceivedFrames = 145;
    d.networkDroppedFrames = 4294967001ull;
    for (const auto& x : {a, b, c, d})
        acc.addSample(x);
    const auto s = acc.summarize();
    expect(s.networkDroppedFrames == 1, "a huge jump starts a new baseline");
    expect(s.receivedFrames == 45, "normal steps still add up");
    expect(s.networkDropPercent < 5.0, "drop percent stays sane after a wrap");
}

void lowPercentile() {
    std::vector<double> values;
    for (int i = 1; i <= 100; ++i)
        values.push_back(i);
    const auto d = BenchmarkAccumulator::summarizeValues(values);
    near(d.p01, 1.99, 1e-9, "p01 is the low tail (worst 1% for FPS)");

    BenchmarkAccumulator acc(60);
    for (int i = 0; i < 100; ++i) {
        auto x = perfectSample(i * 250);
        x.renderedFps = i == 0 ? 30.0f : 60.0f;
        acc.addSample(x);
    }
    expect(acc.summarize().renderedFps.p01 < 60.0, "a dip shows in the FPS low tail");
}

void queueFaultsCountedOnce() {
    // skipped already includes overflow drops and pacing skips.
    BenchmarkSummary s;
    s.sampleCount = 241;
    s.renderedFps.mean = 60.0;
    s.queueUnderflows = 1;
    s.queueSkippedFrames = 5;
    s.queueOverflowDrops = 5;
    s.queuePacingSkips = 0;
    s.queueResyncs = 1;
    near(BenchmarkAccumulator::calculateStabilityScore(s, 60), 100.0 - 7 * 0.75, 1e-9,
         "overflow drops are not counted twice");
}

void stallsLowerTheSourceFps() {
    // The decoder's FPS only moves when a frame arrives, so it keeps the last
    // value while the stream is stopped: 60 s at 60 fps with 10 s of nothing.
    BenchmarkAccumulator acc(60);
    uint64_t received = 1000;
    for (int i = 0; i <= 240; ++i) {
        auto sample = perfectSample(static_cast<uint64_t>(i) * 250);
        if ((i < 100 || i >= 140) && i % 2 == 0)
            received += 30; // published twice a second
        sample.totalReceivedFrames = received;
        acc.addSample(sample);
    }
    const auto s = acc.summarize();
    near(s.hostFps.mean, 50.0, 1.5, "host FPS counts the time the stream was stopped");
    near(s.receivedFps.mean, 50.0, 1.5, "and so does the received FPS");
    near(s.decodedFps.mean, 50.0, 1.5, "and the decoded FPS");

    BenchmarkAccumulator end(60);
    for (int i = 0; i <= 240; ++i) {
        auto sample = perfectSample(static_cast<uint64_t>(i) * 250);
        sample.totalReceivedFrames = 1000 + static_cast<uint64_t>(std::min(i, 200)) * 15;
        end.addSample(sample);
    }
    near(end.summarize().hostFps.mean, 50.0, 1.5, "a stop at the end counts too");

    // Time spent in the menu is not a stall.
    BenchmarkAccumulator paused(60);
    auto before = perfectSample(0);
    before.totalReceivedFrames = 1000;
    auto after = perfectSample(5000);
    after.totalReceivedFrames = 1000;
    after.segmentStart = true;
    paused.addSample(before);
    paused.addSample(after);
    near(paused.summarize().hostFps.mean, 60.0, 1e-9, "a pause does not lower the FPS");
}

void repeatsAreNotFaults() {
    // A 57 fps source repeats about 180 frames a minute on a 60 Hz screen.
    BenchmarkAccumulator acc(60);
    for (int i = 0; i <= 240; ++i) {
        auto sample = perfectSample(static_cast<uint64_t>(i) * 250);
        sample.queueRepeatedFrames = 10 + static_cast<uint64_t>(i);
        acc.addSample(sample);
    }
    const auto s = acc.summarize();
    expect(s.queueRepeatedFrames == 240, "repeated frames are a delta");
    near(s.stabilityScore, 100.0, 1e-9, "repeats do not lower the score");
}
} // namespace

int main() {
    percentiles();
    duration();
    counters();
    unknownValuesAreSkipped();
    stability();
    repeatsAreNotFaults();
    stallsLowerTheSourceFps();
    pausesStartNewSegments();
    implausibleJumpIsAReset();
    lowPercentile();
    queueFaultsCountedOnce();
    return selene_test::finish();
}
