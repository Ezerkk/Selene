// Selene: in-stream Performance tab with the 60 s benchmark.
// Inspired by the Performance tab of Artemis-Switch (antoinebou12), GPLv3.
#include "performance_tab.hpp"

#include "Settings.hpp"
#include "streaming_view.hpp"

#ifdef SELENE_BUILD
#include "BenchmarkRuntime.hpp"
#endif

#include <fmt/format.h>

using namespace brls;
using namespace brls::literals;

PerformanceTab::PerformanceTab(StreamingView* streamView) : streamView(streamView) {
    this->inflateFromXMLRes("xml/views/ingame_overlay/performance_tab.xml");

#ifdef SELENE_BUILD
    benchmarkAction->registerClickAction([this](View* view) {
        auto& runtime = selene::benchmark::BenchmarkRuntime::instance();
        if (runtime.state() == selene::benchmark::BenchmarkRuntime::State::Running) {
            runtime.cancel();
            refresh();
            return true;
        }
        if (!this->streamView->startBenchmark()) {
            Application::notify("selene/performance/start_failed"_i18n);
            return true;
        }
        // Collection only counts with the game on screen: close the overlay.
        this->dismiss();
        return true;
    });
#endif
    refresh();
}

void PerformanceTab::addResult(const std::string& title, const std::string& value) {
    auto* cell = new DetailCell();
    cell->setText(title);
    cell->setDetailText(value);
    results->addView(cell);
}

void PerformanceTab::refresh() {
    results->clearViews();
    debugWarning->setVisibility(Settings::instance().write_log() ? Visibility::VISIBLE : Visibility::GONE);

#ifdef SELENE_BUILD
    using selene::benchmark::BenchmarkRuntime;
    auto& runtime = BenchmarkRuntime::instance();
    const auto state = runtime.state();

    benchmarkAction->setText(state == BenchmarkRuntime::State::Running ? "selene/performance/cancel"_i18n
                                                                         : "selene/performance/start"_i18n);
    switch (state) {
    case BenchmarkRuntime::State::Running:
        benchmarkAction->setDetailText(fmt::format(fmt::runtime("selene/performance/state_running"_i18n),
                                                   static_cast<int>(runtime.collectedSeconds()),
                                                   static_cast<int>(BenchmarkRuntime::kDurationSeconds)));
        break;
    case BenchmarkRuntime::State::Saved:
        benchmarkAction->setDetailText(
            fmt::format(fmt::runtime("selene/performance/state_saved"_i18n), runtime.lastFile()));
        break;
    case BenchmarkRuntime::State::Failed:
        benchmarkAction->setDetailText("selene/performance/state_failed"_i18n);
        break;
    case BenchmarkRuntime::State::Cancelled:
        benchmarkAction->setDetailText("selene/performance/state_cancelled"_i18n);
        break;
    default:
        benchmarkAction->setDetailText("selene/performance/state_idle"_i18n);
        break;
    }

    const auto record = runtime.lastRecord();
    if (!record) {
        addResult("selene/performance/no_result"_i18n, "");
        return;
    }

    const auto& s = record->summary;
    const auto& d = record->runtime;
    addResult("selene/performance/score"_i18n, fmt::format("{:.0f} / 100", s.stabilityScore));
    addResult("selene/performance/fps"_i18n,
              fmt::format("{:.1f} / {:.1f}", s.renderedFps.mean, s.renderedFps.p01));
    addResult("selene/performance/host_fps"_i18n, fmt::format("{:.1f}", s.hostFps.mean));
    addResult("selene/performance/loss"_i18n,
              fmt::format("{:.2f}% ({})", s.networkDropPercent, s.networkDroppedFrames));
    addResult("selene/performance/receive"_i18n, fmt::format("{:.1f} ms", s.receiveMs.p99));
    addResult("selene/performance/decode"_i18n, fmt::format("{:.1f} ms", s.decodeMs.p99));
    addResult("selene/performance/frame_latency"_i18n,
              fmt::format("{:.0f} / {:.0f} ms", s.frameLatencyMs.mean, s.frameLatencyMs.p99));
    addResult("selene/performance/render"_i18n, fmt::format("{:.1f} ms", s.renderMs.p99));
    addResult("selene/performance/rtt"_i18n, fmt::format("{:.0f} / {:.0f} ms", s.rttMs.mean, s.rttMs.p95));
    addResult("selene/performance/wifi"_i18n, s.wifiSignalMin < 0 ? "selene/performance/wifi_none"_i18n
                                                                   : fmt::format("{}/3", s.wifiSignalMin));
    addResult("selene/performance/mode"_i18n, d.operationMode == "handheld" ? "selene/performance/mode_handheld"_i18n
                                              : d.operationMode == "docked" ? "selene/performance/mode_docked"_i18n
                                                                            : d.operationMode);
    addResult("selene/performance/clocks"_i18n, fmt::format("{} / {} / {} MHz", d.cpuMHz, d.gpuMHz, d.memMHz));
#else
    benchmarkAction->setText("selene/performance/start"_i18n);
    benchmarkAction->setDetailText("selene/performance/unavailable"_i18n);
#endif
}
