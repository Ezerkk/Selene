// Portado do Artemis-Switch (antoinebou12), GPLv3.
#pragma once

#include "BenchmarkExport.hpp"

#include <filesystem>
#include <optional>

namespace selene::benchmark {

// Writes selene-YYYYMMDD-HHMMSS.json into `directory` and appends one row to
// benchmarks.csv there (header first when the CSV is new). Returns the JSON path,
// or nullopt when anything fails; a failed save leaves no JSON behind.
std::optional<std::filesystem::path> saveBenchmark(const std::filesystem::path& directory,
                                                   const BenchmarkRecord& record);

} // namespace selene::benchmark
