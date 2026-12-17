// Portado do Artemis-Switch (antoinebou12), GPLv3.
#include "BenchmarkFileStore.hpp"

#include <cctype>
#include <fstream>

namespace selene::benchmark {
namespace {

// "2026-12-17T21:05:09" -> "selene-20261217-210509"
std::string fileStem(const std::string& capturedAt) {
    std::string stem = "selene-";
    for (unsigned char c : capturedAt) {
        if (std::isdigit(c))
            stem.push_back(static_cast<char>(c));
        else if (c == 'T' || c == ' ')
            stem.push_back('-');
    }
    return stem == "selene-" ? "selene-benchmark" : stem;
}

} // namespace

std::optional<std::filesystem::path> saveBenchmark(const std::filesystem::path& directory,
                                                   const BenchmarkRecord& record) {
    std::error_code error;
    std::filesystem::create_directories(directory, error);
    if (error || !std::filesystem::is_directory(directory, error))
        return std::nullopt;

    const auto jsonPath = directory / (fileStem(record.capturedAt) + ".json");
    const auto csvPath = directory / "benchmarks.csv";

    {
        std::ofstream json(jsonPath, std::ios::binary | std::ios::trunc);
        if (!json)
            return std::nullopt;
        json << toJson(record);
        json.flush();
        if (!json.good()) {
            json.close();
            std::filesystem::remove(jsonPath, error);
            return std::nullopt;
        }
    }

    const bool csvIsNew = !std::filesystem::exists(csvPath, error);
    std::ofstream csv(csvPath, std::ios::binary | std::ios::app);
    if (csv) {
        if (csvIsNew)
            csv << csvHeader() << "\r\n";
        csv << toCsvRow(record) << "\r\n";
        csv.flush();
    }
    if (!csv || !csv.good()) {
        std::filesystem::remove(jsonPath, error);
        return std::nullopt;
    }
    return jsonPath;
}

} // namespace selene::benchmark
