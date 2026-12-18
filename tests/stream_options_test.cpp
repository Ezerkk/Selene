#include "streaming/LatencyMode.hpp"
#include "streaming/PacketSize.hpp"
#include "test_main.hpp"

#include <string>

using namespace selene::streaming;
using selene_test::expect;

namespace {

void latencyModes() {
    for (auto mode : {LatencyMode::Stable, LatencyMode::Balanced, LatencyMode::Low}) {
        expect(latencyModeFromQueueSize(queueSizeFor(mode)) == mode, "a saved mode loads back");
        expect(latencyModeFromInt(static_cast<int>(mode)) == mode, "a selector position is its mode");
    }
    expect(queueSizeFor(LatencyMode::Stable) == 3, "Stable is the queue size XITRIX ships");
    expect(latencyModeFromQueueSize(0) == LatencyMode::Low, "queue size 0 is Low");
    expect(latencyModeFromQueueSize(9) == LatencyMode::Stable, "a larger saved queue is Stable");
    expect(latencyModeFromInt(7) == LatencyMode::Stable, "an unknown position is Stable");
    expect(latencyModeFromInt(-1) == LatencyMode::Stable, "no selection is Stable");

    expect(reserveForQueueSize(3) == 2 && reserveForQueueSize(2) == 1 && reserveForQueueSize(1) == 0,
           "reserves of 2, 1 and 0 frames");
    expect(reserveForQueueSize(0) == 0 && reserveForQueueSize(9) == 2, "the reserve stays between 0 and 2");

    expect(latencyModeName(LatencyMode::Stable) == std::string("stable") &&
               latencyModeName(LatencyMode::Balanced) == std::string("balanced") &&
               latencyModeName(LatencyMode::Low) == std::string("low"),
           "names for the benchmark files");
}

void packetSizes() {
    for (int size : {1392, 1200, 1024})
        expect(validPacketSize(size) == size, "an offered packet size is kept");
    for (int size : {0, -1, 1391, 5000})
        expect(validPacketSize(size) == 1392, "any other packet size is the default");
    expect(kPacketSizes.front() == 1392, "the default comes first");
    for (int size : kPacketSizes)
        expect(size % 16 == 0, "moonlight-common-c keeps multiples of 16");
    expect(packetSizeIndex(1200) == 1 && packetSizeIndex(5000) == 0, "selector position of a saved size");
}

} // namespace

int main() {
    latencyModes();
    packetSizes();
    return selene_test::finish();
}
