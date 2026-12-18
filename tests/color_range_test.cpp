#include "streaming/video/ColorRange.hpp"
#include "test_main.hpp"

using selene::video::resolveFrameColorFull;
using selene_test::expect;

int main() {
    // Switch hardware decoder frames: the decoder mislabels the range, so the
    // range negotiated with the host wins.
    expect(resolveFrameColorFull(true, true, true), "hw frame, full requested, frame says full -> full");
    expect(resolveFrameColorFull(false, true, true), "hw frame, full requested, frame says limited -> full");
    expect(!resolveFrameColorFull(true, true, false), "hw frame, limited requested, frame says full -> limited");
    expect(!resolveFrameColorFull(false, true, false), "hw frame, limited requested -> limited");

    // Other frames carry a trustworthy range.
    expect(resolveFrameColorFull(true, false, false), "sw frame says full -> full");
    expect(resolveFrameColorFull(true, false, true), "sw frame says full, full requested -> full");
    expect(!resolveFrameColorFull(false, false, true), "sw frame says limited, full requested -> limited");
    expect(!resolveFrameColorFull(false, false, false), "sw frame says limited -> limited");
    return selene_test::finish();
}
