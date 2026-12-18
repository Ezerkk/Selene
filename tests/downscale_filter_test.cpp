#include "streaming/video/DownscaleFilter.hpp"
#include "test_main.hpp"

#include <string>
#include <utility>
#include <vector>

using namespace selene::video;
using selene_test::expect;
using selene_test::near;

namespace {
constexpr double kEps = 1e-4;

void expectTaps(const std::vector<DownscaleTap>& taps, const std::vector<std::pair<int, double>>& expected,
                const std::string& name) {
    expect(taps.size() == expected.size(),
           name + ": " + std::to_string(taps.size()) + " taps, expected " + std::to_string(expected.size()));
    for (size_t i = 0; i < taps.size() && i < expected.size(); i++) {
        expect(taps[i].texel == expected[i].first, name + ": tap " + std::to_string(i) + " texel");
        near(taps[i].weight, expected[i].second, kEps, name + ": tap " + std::to_string(i) + " weight");
    }
}

double weightOf(const std::vector<DownscaleTap>& taps, int texel) {
    for (const auto& tap : taps)
        if (tap.texel == texel)
            return tap.weight;
    return 0.0;
}

void filterNames() {
    expect(downscaleFilterFromInt(-1) == DownscaleFilter::Bilinear, "-1 is Bilinear");
    expect(downscaleFilterFromInt(0) == DownscaleFilter::Bilinear, "0 is Bilinear");
    expect(downscaleFilterFromInt(1) == DownscaleFilter::Smooth, "1 is Smooth");
    expect(downscaleFilterFromInt(2) == DownscaleFilter::Sharp, "2 is Sharp");
    expect(downscaleFilterFromInt(3) == DownscaleFilter::Bilinear, "3 is Bilinear");
    expect(std::string(downscaleFilterName(DownscaleFilter::Bilinear)) == "bilinear", "bilinear name");
    expect(std::string(downscaleFilterName(DownscaleFilter::Smooth)) == "smooth", "smooth name");
    expect(std::string(downscaleFilterName(DownscaleFilter::Sharp)) == "sharp", "sharp name");
}

void smoothIsExactArea() {
    expectTaps(downscaleTaps(DownscaleFilter::Smooth, 0, 1.5f, 1920), {{0, 2.0 / 3.0}, {1, 1.0 / 3.0}},
               "smooth 1.5x out 0");
    expectTaps(downscaleTaps(DownscaleFilter::Smooth, 1, 1.5f, 1920), {{1, 1.0 / 3.0}, {2, 2.0 / 3.0}},
               "smooth 1.5x out 1");
    expectTaps(downscaleTaps(DownscaleFilter::Smooth, 0, 2.0f, 2560), {{0, 0.5}, {1, 0.5}}, "smooth 2x out 0");
}

void sharpIsCatmullRom() {
    expectTaps(downscaleTaps(DownscaleFilter::Sharp, 5, 1.0f, 100), {{5, 1.0}}, "sharp 1x is the texel itself");

    const auto taps = downscaleTaps(DownscaleFilter::Sharp, 3, 2.0f, 2560);
    expect(taps.size() == 8, "sharp 2x away from the edge has 8 taps");
    expect(!taps.empty() && taps.front().texel == 3 && taps.back().texel == 10, "sharp 2x out 3 covers texels 3..10");
    for (int i = 0; i < 4; i++)
        near(weightOf(taps, 3 + i), weightOf(taps, 10 - i), kEps, "sharp 2x is symmetric at " + std::to_string(i));
    near(weightOf(taps, 6), 0.43359, kEps, "sharp 2x centre weight");
    near(weightOf(taps, 5), 0.11328, kEps, "sharp 2x second weight");
    near(weightOf(taps, 4), -0.03516, kEps, "sharp 2x first negative lobe");
    near(weightOf(taps, 3), -0.01172, kEps, "sharp 2x outer negative lobe");
}

void everyPixelSumsToOne() {
    for (DownscaleFilter filter : {DownscaleFilter::Smooth, DownscaleFilter::Sharp}) {
        for (float ratio : {1.5f, 2.0f}) {
            const int srcSize = static_cast<int>(1280 * ratio);
            bool sumsOk = true, texelsOk = true, countOk = true;
            for (int out = 0; out < 1280; out++) {
                const auto taps = downscaleTaps(filter, out, ratio, srcSize);
                double sum = 0.0;
                for (const auto& tap : taps) {
                    sum += tap.weight;
                    texelsOk = texelsOk && tap.texel >= 0 && tap.texel < srcSize;
                }
                sumsOk = sumsOk && std::fabs(sum - 1.0) < kEps;
                countOk = countOk && static_cast<int>(taps.size()) <= kMaxDownscaleTaps;
            }
            const std::string name = std::string(downscaleFilterName(filter)) + " " + std::to_string(ratio);
            expect(sumsOk, name + ": every output pixel sums to 1");
            expect(texelsOk, name + ": every texel is inside the source");
            expect(countOk, name + ": tap count fits the shader loop");
        }
    }

    const auto edge = downscaleTaps(DownscaleFilter::Sharp, 0, 1.5f, 1920);
    double sum = 0.0;
    bool inside = true;
    for (const auto& tap : edge) {
        sum += tap.weight;
        inside = inside && tap.texel >= 0;
    }
    expect(inside, "sharp at the left edge clamps texels to 0");
    near(sum, 1.0, kEps, "sharp at the left edge sums to 1");
}

void whenToDownscale() {
    expect(shouldDownscale(DownscaleFilter::Smooth, 1920, 1080, 1280, 720), "1080p on handheld downscales");
    expect(shouldDownscale(DownscaleFilter::Sharp, 2560, 1440, 1280, 720), "1440p on handheld downscales (2x)");
    expect(!shouldDownscale(DownscaleFilter::Bilinear, 1920, 1080, 1280, 720), "Bilinear keeps today's path");
    expect(!shouldDownscale(DownscaleFilter::Smooth, 1280, 720, 1280, 720), "same size does not downscale");
    expect(!shouldDownscale(DownscaleFilter::Smooth, 1920, 1080, 1920, 1080), "1080p in dock does not downscale");
    expect(!shouldDownscale(DownscaleFilter::Smooth, 1920, 1200, 1280, 720), "different aspect does not downscale");
    expect(!shouldDownscale(DownscaleFilter::Smooth, 3840, 2160, 1280, 720), "ratio above 2 does not downscale");
    expect(!shouldDownscale(DownscaleFilter::Smooth, 1920, 1080, 0, 0), "unknown screen does not downscale");
}
} // namespace

int main() {
    filterNames();
    smoothIsExactArea();
    sharpIsCatmullRom();
    everyPixelSumsToOne();
    whenToDownscale();
    return selene_test::finish();
}
