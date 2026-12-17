#include "benchmark/BenchmarkExport.hpp"
#include "benchmark/BenchmarkFileStore.hpp"
#include "test_main.hpp"

#include <borealis/extern/nlohmann/json.hpp>

#include <filesystem>
#include <fstream>
#include <string>

using namespace selene::benchmark;
using selene_test::expect;
namespace fs = std::filesystem;

namespace {
BenchmarkRecord sampleRecord(const std::string& capturedAt) {
    BenchmarkRecord r;
    r.capturedAt = capturedAt;
    r.seleneVersion = "0.0.1";
    r.profile = {1920, 1080, 60, 20000, 1392, "HEVC, 10-bit"};
    r.runtime.operationMode = "handheld";
    r.runtime.cpuMHz = 1020;
    r.runtime.gpuMHz = 460;
    r.runtime.memMHz = 1331;
    r.summary.sampleCount = 241;
    r.summary.durationSeconds = 60.0;
    r.summary.renderedFps.mean = 58.1;
    r.summary.stabilityScore = 87.5;
    return r;
}

// Counts CSV columns, ignoring commas inside quotes.
size_t csvColumns(const std::string& line) {
    size_t columns = 1;
    bool quoted = false;
    for (char c : line) {
        if (c == '"')
            quoted = !quoted;
        else if (c == ',' && !quoted)
            ++columns;
    }
    return columns;
}

size_t countLines(const fs::path& file) {
    std::ifstream in(file);
    size_t lines = 0;
    std::string line;
    while (std::getline(in, line))
        ++lines;
    return lines;
}

size_t countJson(const fs::path& dir) {
    size_t count = 0;
    for (const auto& entry : fs::directory_iterator(dir))
        if (entry.path().extension() == ".json")
            ++count;
    return count;
}

void json() {
    const auto j = nlohmann::json::parse(toJson(sampleRecord("2026-12-17T21:05:09")));
    expect(j["schema"] == 1, "schema version is 1");
    expect(j["captured_at"] == "2026-12-17T21:05:09", "capture time");
    expect(j["selene_version"] == "0.0.1", "Selene version");
    expect(j["profile"]["packet_size"] == 1392, "packet size in the profile");
    expect(j["profile"]["codec"] == "HEVC, 10-bit", "codec string survives escaping");
    expect(j["device"]["cpu_mhz"] == 1020, "CPU clock in MHz");
    expect(j["device"]["operation_mode"] == "handheld", "operation mode");
    expect(j["summary"]["rendered_fps"]["mean"].get<double>() > 58.0, "rendered FPS distribution");
    expect(j["summary"]["rendered_fps"].contains("p01"), "distributions carry the low tail");
    expect(j["summary"].contains("rtt_ms") && j["summary"].contains("wifi_signal_min"), "network fields");
    for (const char* key : {"host", "app", "ip", "mac", "host_name", "app_name"}) {
        expect(!j.contains(key) && !j["profile"].contains(key) && !j["device"].contains(key),
               std::string("no personal field: ") + key);
    }
}

void csv() {
    const auto header = csvHeader();
    const auto row = toCsvRow(sampleRecord("2026-12-17T21:05:09"));
    expect(csvColumns(header) == csvColumns(row), "header and row have the same number of columns");
    expect(row.find("\"HEVC, 10-bit\"") != std::string::npos, "a value with a comma is quoted");
    expect(header.rfind("schema,", 0) == 0 && row.rfind("1,", 0) == 0, "CSV starts with the schema version");
    expect(header.find("rendered_fps_low1") != std::string::npos, "CSV has the FPS low tail");
    expect(header.find("queue_overflow_drops") != std::string::npos, "CSV has overflow drops");
    expect(header.find('\n') == std::string::npos && row.find('\n') == std::string::npos, "one line each");
}

void store() {
    const fs::path dir = fs::temp_directory_path() / "selene-benchmark-test";
    fs::remove_all(dir);

    const auto first = saveBenchmark(dir, sampleRecord("2026-12-17T21:05:09"));
    const auto second = saveBenchmark(dir, sampleRecord("2026-12-17T21:07:30"));
    expect(first && second, "both saves succeed");
    expect(first && first->filename() == "selene-20261217-210509.json", "file name from capture time");
    expect(countJson(dir) == 2, "one JSON per run");
    expect(countLines(dir / "benchmarks.csv") == 3, "CSV has a header and one row per run");

    // A directory path that is actually a file: nothing may be written.
    const fs::path blocker = dir / "blocked";
    std::ofstream(blocker) << "x";
    expect(!saveBenchmark(blocker, sampleRecord("2026-12-17T21:09:00")), "save into a file path fails");
    expect(countJson(dir) == 2, "a failed save leaves no JSON behind");

    fs::remove_all(dir);
}
} // namespace

int main() {
    json();
    csv();
    store();
    return selene_test::finish();
}
