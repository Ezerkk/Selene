#include "benchmark/BenchmarkExport.hpp"
#include "benchmark/BenchmarkFileStore.hpp"
#include "test_main.hpp"

#include <borealis/extern/nlohmann/json.hpp>

#include <filesystem>
#include <fstream>
#include <string>

using namespace selene::benchmark;
using selene_test::expect;
using selene_test::near;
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
    expect(j["schema"] == 3, "schema version is 3");
    expect(j["profile"]["latency_mode"] == "stable", "default latency level");
    expect(j["captured_at"] == "2026-12-17T21:05:09", "capture time");
    expect(j["selene_version"] == "0.0.1", "Selene version");
    expect(j["profile"]["packet_size"] == 1392, "packet size in the profile");
    expect(j["profile"]["codec"] == "HEVC, 10-bit", "codec string survives escaping");
    expect(j["device"]["cpu_mhz"] == 1020, "CPU clock in MHz");
    expect(j["device"]["operation_mode"] == "handheld", "operation mode");
    expect(j["summary"]["rendered_fps"]["mean"].get<double>() > 58.0, "rendered FPS distribution");
    expect(j["summary"]["rendered_fps"].contains("p01"), "distributions carry the low tail");
    expect(j["summary"].contains("rtt_ms") && j["summary"].contains("wifi_signal_min"), "network fields");
    expect(j["image"]["downscale"] == "bilinear" && j["image"]["color_range"] == "limited",
           "default image settings");

    auto record = sampleRecord("2026-12-17T21:05:09");
    record.profile.image = {"smooth", false, true, 20, true, 3, true};
    const auto img = nlohmann::json::parse(toJson(record))["image"];
    expect(img["downscale"] == "smooth", "image: downscale filter");
    expect(img["upscaling"] == false, "image: upscaling");
    expect(img["rcas"] == true && img["rcas_strength"] == 20, "image: RCAS and strength");
    expect(img["dithering"] == true && img["dithering_strength"] == 3, "image: dithering and strength");
    expect(img["color_range"] == "full", "image: color range");
    record.profile.latencyMode = "low";
    record.summary.frameLatencyMs.mean = 31.25;
    record.summary.queueRepeatedFrames = 42;
    const auto latency = nlohmann::json::parse(toJson(record));
    expect(latency["profile"]["latency_mode"] == "low", "latency level in the profile");
    near(latency["summary"]["frame_latency_ms"]["mean"].get<double>(), 31.25, 1e-9, "arrival-to-draw time");
    expect(latency["summary"]["queue_repeated_frames"] == 42, "repeated frames");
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
    expect(header.rfind("schema,", 0) == 0 && row.rfind("3,", 0) == 0, "CSV starts with the schema version");
    const std::string lastColumns = ",downscale,upscaling,rcas,rcas_strength,dithering,dithering_strength,color_range"
                                    ",latency_mode,frame_latency_ms_mean,frame_latency_ms_p99,queue_repeated_frames";
    expect(header.ends_with(lastColumns), "CSV ends with the image and latency columns");
    auto record = sampleRecord("2026-12-17T21:05:09");
    record.profile.image = {"smooth", false, true, 20, true, 3, true};
    record.profile.latencyMode = "balanced";
    record.summary.frameLatencyMs.mean = 33.333;
    record.summary.frameLatencyMs.p99 = 40.5;
    record.summary.queueRepeatedFrames = 12;
    const auto imageRow = toCsvRow(record);
    const std::string lastValues = ",smooth,0,1,20,1,3,full,balanced,33.33,40.50,12";
    expect(imageRow.ends_with(lastValues), "CSV row ends with the image and latency values");
    expect(csvColumns(header) == csvColumns(imageRow), "image row has as many columns as the header");

    // The filter cost is in the CSV too, so a spreadsheet can compare runs.
    expect(header.find(",gpu_render_ms_mean,gpu_render_ms_p99,") != std::string::npos, "CSV has the GPU time");
    auto timed = sampleRecord("2026-12-17T21:05:09");
    timed.summary.gpuRenderMs.mean = 1.234;
    timed.summary.gpuRenderMs.p99 = 2.5;
    expect(toCsvRow(timed).find(",1.23,2.50,") != std::string::npos, "CSV row has the GPU time mean and P99");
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

std::string readFile(const fs::path& file) {
    std::ifstream in(file, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

void oldCsvIsKeptApart() {
    const fs::path dir = fs::temp_directory_path() / "selene-benchmark-schema-test";
    fs::remove_all(dir);
    fs::create_directories(dir);
    const std::string oldCsv = "schema,captured_at,old\r\n1,2026-12-01T10:00:00,x\r\n";
    std::ofstream(dir / "benchmarks.csv", std::ios::binary) << oldCsv;

    expect(saveBenchmark(dir, sampleRecord("2026-12-17T21:05:09")).has_value(), "save next to an old CSV");
    expect(readFile(dir / "benchmarks-schema1.csv") == oldCsv, "old CSV kept intact under a new name");
    expect(readFile(dir / "benchmarks.csv").rfind(csvHeader() + "\r\n", 0) == 0, "new CSV starts with the current header");
    expect(countLines(dir / "benchmarks.csv") == 2, "new CSV has the header and one row");

    // A second old CSV never overwrites the first one set aside.
    std::ofstream(dir / "benchmarks.csv", std::ios::binary | std::ios::trunc) << oldCsv;
    expect(saveBenchmark(dir, sampleRecord("2026-12-17T21:07:30")).has_value(), "save next to another old CSV");
    expect(fs::exists(dir / "benchmarks-schema1-2.csv"), "second old CSV gets its own name");
    expect(readFile(dir / "benchmarks-schema1.csv") == oldCsv, "first old CSV untouched");

    // An old file from schema 2 is named after its own schema, not "schema1".
    std::ofstream(dir / "benchmarks.csv", std::ios::binary | std::ios::trunc)
        << "schema,captured_at,older_columns\r\n2,2026-12-17T20:00:00,x\r\n";
    expect(saveBenchmark(dir, sampleRecord("2026-12-17T21:08:30")).has_value(), "save next to an old schema-2 CSV");
    expect(fs::exists(dir / "benchmarks-schema2.csv"), "old schema-2 CSV is kept as benchmarks-schema2.csv");

    // Same header: rows keep appending to the same file.
    expect(saveBenchmark(dir, sampleRecord("2026-12-17T21:09:30")).has_value(), "save with the current header");
    expect(countLines(dir / "benchmarks.csv") == 3, "current CSV keeps appending");
    fs::remove_all(dir);
}
} // namespace

int main() {
    json();
    csv();
    store();
    oldCsvIsKeptApart();
    return selene_test::finish();
}
