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

// Selene: a CSV whose header is not the current one (older schema) is moved
// aside, so new rows never land under the wrong columns. Returns false when
// the file cannot be read or moved; nothing is written then.
bool setAsideOldCsv(const std::filesystem::path& csvPath) {
    std::error_code error;
    const bool exists = std::filesystem::exists(csvPath, error);
    if (error)
        return false;
    if (!exists)
        return true;

    std::string firstLine;
    std::string firstRow;
    {
        std::ifstream in(csvPath, std::ios::binary);
        if (!in)
            return false;
        std::getline(in, firstLine);
        std::getline(in, firstRow);
    }
    if (!firstLine.empty() && firstLine.back() == '\r')
        firstLine.pop_back();
    if (firstLine == csvHeader())
        return true;

    // Every row starts with its schema number; v0.1/v0.2 files are schema 1.
    std::string schema;
    for (char c : firstRow) {
        if (!std::isdigit(static_cast<unsigned char>(c)))
            break;
        schema.push_back(c);
    }
    if (schema.empty())
        schema = "1";

    const auto directory = csvPath.parent_path();
    const std::string stem = "benchmarks-schema" + schema;
    std::filesystem::path target = directory / (stem + ".csv");
    for (int n = 2; std::filesystem::exists(target, error); n++) {
        if (error)
            return false;
        target = directory / (stem + "-" + std::to_string(n) + ".csv");
    }
    if (error)
        return false;
    std::filesystem::rename(csvPath, target, error);
    return !error;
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

    if (!setAsideOldCsv(csvPath)) {
        std::filesystem::remove(jsonPath, error);
        return std::nullopt;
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
