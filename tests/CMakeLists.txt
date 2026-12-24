# Selene host unit tests: pure C++ parts of the app, built with the PC compiler.
# Run: cmake -S tests -B build/tests && cmake --build build/tests && ctest --test-dir build/tests --output-on-failure
cmake_minimum_required(VERSION 3.20)
project(SeleneTests LANGUAGES CXX)

get_filename_component(REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Tests rely on their own checks, never on assert, but keep NDEBUG out anyway.
add_compile_options(-UNDEBUG)

enable_testing()

function(selene_add_test name)
    list(TRANSFORM ARGN PREPEND "${REPO_ROOT}/")
    add_executable(${name} ${ARGN})
    target_include_directories(${name} PRIVATE "${REPO_ROOT}/app/src" "${REPO_ROOT}/tests")
    add_test(NAME ${name} COMMAND ${name})
endfunction()

selene_add_test(benchmark_accumulator_test
    tests/benchmark_accumulator_test.cpp
    app/src/benchmark/BenchmarkAccumulator.cpp)

selene_add_test(benchmark_export_test
    tests/benchmark_export_test.cpp
    app/src/benchmark/BenchmarkExport.cpp
    app/src/benchmark/BenchmarkFileStore.cpp)
target_include_directories(benchmark_export_test PRIVATE "${REPO_ROOT}/extern/borealis/library/include")

selene_add_test(active_clock_test
    tests/active_clock_test.cpp)

selene_add_test(abnt2_keymap_test
    tests/abnt2_keymap_test.cpp
    app/src/keyboards/keyboard_keys.cpp
    app/src/keyboards/abnt2_keymap.cpp)

selene_add_test(host_key_sync_test
    tests/host_key_sync_test.cpp
    app/src/keyboards/host_key_sync.cpp)

selene_add_test(downscale_filter_test
    tests/downscale_filter_test.cpp
    app/src/streaming/video/DownscaleFilter.cpp)

selene_add_test(color_range_test
    tests/color_range_test.cpp)

selene_add_test(gpu_timing_test
    tests/gpu_timing_test.cpp)

selene_add_test(frame_pacer_test
    tests/frame_pacer_test.cpp
    app/src/streaming/FramePacer.cpp)

selene_add_test(stream_options_test
    tests/stream_options_test.cpp)

selene_add_test(stats_window_test
    tests/stats_window_test.cpp)

selene_add_test(request_gate_test
    tests/request_gate_test.cpp)

selene_add_test(own_shortcut_test
    tests/own_shortcut_test.cpp)
