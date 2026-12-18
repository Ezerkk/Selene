#include "streaming/video/GpuTiming.hpp"
#include "test_main.hpp"

using selene::video::gpuPassMicros;
using selene_test::expect;

int main() {
    // The Switch GPU timer runs at 19.2 MHz: ns = ticks * 625 / 384.
    const auto oneFrame = gpuPassMicros(0, 384000);
    expect(oneFrame.has_value() && *oneFrame == 625, "384000 ticks are 625 us");

    const auto tenMs = gpuPassMicros(0, 384ull * 16000);
    expect(tenMs.has_value() && *tenMs == 10000, "6144000 ticks are 10 ms");

    expect(!gpuPassMicros(1000, 1000).has_value(), "no time passed is not a sample");
    expect(!gpuPassMicros(2000, 1000).has_value(), "end before start is a stale read");
    expect(!gpuPassMicros(0, 384ull * 160002).has_value(), "over 100 ms is a stale read");
    return selene_test::finish();
}
