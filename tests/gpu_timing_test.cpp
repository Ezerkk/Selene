#include "streaming/video/GpuTiming.hpp"
#include "test_main.hpp"

using selene::video::GpuPassTimer;
using selene::video::gpuPassMicros;
using selene_test::expect;

int main() {
    // The Switch GPU timer runs at 614.4 MHz: ns = ticks * 625 / 384.
    const auto oneFrame = gpuPassMicros(0, 384000);
    expect(oneFrame.has_value() && *oneFrame == 625, "384000 ticks are 625 us");

    const auto tenMs = gpuPassMicros(0, 384ull * 16000);
    expect(tenMs.has_value() && *tenMs == 10000, "6144000 ticks are 10 ms");

    expect(!gpuPassMicros(1000, 1000).has_value(), "no time passed is not a sample");
    expect(!gpuPassMicros(2000, 1000).has_value(), "end before start is a stale read");
    expect(!gpuPassMicros(0, 384ull * 160002).has_value(), "over 100 ms is a stale read");

    // The GPU writes the start and the end of each frame over
    // the last ones; the CPU looks once per frame.
    constexpr uint64_t ms = 614400; // ticks

    // The GPU is already done at every look (handheld).
    GpuPassTimer done;
    expect(done.sample(100 * ms, 108 * ms) == 8000u, "finished frame: end - start");
    expect(done.sample(116 * ms, 124 * ms) == 8000u, "next finished frame");
    expect(!done.sample(132 * ms, 124 * ms).has_value(), "first look at a running frame has no start to pair");
    expect(done.sample(132 * ms, 140 * ms) == 8000u, "that frame once finished");

    // The GPU is still drawing at every look (docked: no sample at all before):
    // the end on screen belongs to the start seen one look earlier.
    GpuPassTimer running;
    expect(!running.sample(100 * ms, 87 * ms).has_value(), "running: first look");
    expect(running.sample(116 * ms, 103 * ms) == 3000u, "running: previous frame took 3 ms");
    expect(running.sample(132 * ms, 119 * ms) == 3000u, "running: every frame is measured");
    expect(!GpuPassTimer().sample(0, 0).has_value(), "nothing written yet");
    return selene_test::finish();
}
