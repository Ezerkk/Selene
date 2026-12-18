#include "streaming/StatsWindow.hpp"
#include "test_main.hpp"

#include <cstdint>

using selene::streaming::StatsWindow;
using selene_test::expect;
using selene_test::near;

int main() {
    // 60 fps for a minute, counted like the decoder does: every frame adds one,
    // and a closed window turns the count into FPS.
    StatsWindow window;
    int frames = 0, windows = 0;
    double sum = 0;
    for (int i = 0; i < 3600; ++i) {
        ++frames;
        if (const auto elapsed = window.close(1000 + static_cast<uint64_t>(i * 1000.0 / 60.0))) {
            if (windows++ > 0) // the first one also holds the frame that opened it
                sum += frames * 1000.0 / static_cast<double>(*elapsed);
            frames = 0;
        }
    }
    expect(windows > 100, "a window closes about twice a second");
    near(sum / (windows - 1), 60.0, 0.2, "a 60 fps stream reads 60, not 62");

    StatsWindow gap;
    expect(!gap.close(0).has_value(), "the first frame opens the window");
    expect(!gap.close(499).has_value(), "half a second is not over yet");
    expect(gap.close(500) == 500u, "closes after half a second");
    expect(gap.close(3500) == 3000u, "a gap in the stream counts as time");
    expect(gap.close(4100) == 600u, "the next window starts where the last one ended");

    gap.reset();
    expect(!gap.close(9000).has_value(), "a new stream opens a new window");
    return selene_test::finish();
}
