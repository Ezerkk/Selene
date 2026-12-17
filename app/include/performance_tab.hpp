// Selene: in-stream Performance tab with the 60 s benchmark.
// Inspired by the Performance tab of Artemis-Switch (antoinebou12), GPLv3.
#pragma once

#include <borealis.hpp>

class StreamingView;

class PerformanceTab : public brls::Box {
  public:
    explicit PerformanceTab(StreamingView* streamView);

  private:
    StreamingView* streamView;

    void refresh();
    void addResult(const std::string& title, const std::string& value);

    BRLS_BIND(brls::DetailCell, benchmarkAction, "benchmark_action");
    BRLS_BIND(brls::Label, debugWarning, "debug_warning");
    BRLS_BIND(brls::Box, results, "results");
};
