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

    // If the CSV state cannot be read, do not guess (a wrong guess writes a header mid-file).
    const bool csvExists = std::filesystem::exists(csvPath, error);
    if (error) {
        std::filesystem::remove(jsonPath, error);
        return std::nullopt;
    }
    const auto sizeBefore = csvExists ? std::filesystem::file_size(csvPath, error) : 0;
    if (error) {
        std::filesystem::remove(jsonPath, error);
        return std::nullopt;
    }

    bool written = false;
    {
        std::ofstream csv(csvPath, std::ios::binary | std::ios::app);
        if (csv) {
            if (!csvExists)
                csv << csvHeader() << "\r\n";
            csv << toCsvRow(record) << "\r\n";
            csv.flush();
            written = csv.good();
        }
    }
    if (!written) {
        // A half-written row (SD full mid-write) would break the next appended row.
        if (csvExists)
            std::filesystem::resize_file(csvPath, sizeBefore, error);
        else
            std::filesystem::remove(csvPath, error);
        std::filesystem::remove(jsonPath, error);
        return std::nullopt;
    }
    return jsonPath;
}

} // namespace selene::benchmark
