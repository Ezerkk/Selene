// Portado do Artemis-Switch (antoinebou12), GPLv3.
#pragma once

#include "ActiveClock.hpp"
#include "BenchmarkAccumulator.hpp"
#include "BenchmarkExport.hpp"

#include <atomic>
#include <mutex>
#include <optional>
#include <string>
#include <thread>

namespace selene::benchmark {

// Samples the running stream every 250 ms and saves the run once 60 s of
// on-screen time were collected. Owned by nobody; the streaming view cancels it
// before the session goes away.
class BenchmarkRuntime {
  public:
    enum class State { Idle, Running, Saved, Failed, Cancelled };

    static constexpr double kDurationSeconds = 60.0;
    static constexpr int kSampleIntervalMs = 250;

    static BenchmarkRuntime& instance();
    ~BenchmarkRuntime();

    // Starts a run for the given stream; false if one is already running.
    bool start(const StreamProfile& profile);
    // Stops a running benchmark without saving. Safe to call at any time.
    // With notifyUser, a run that was still collecting shows "benchmark cancelled".
    void cancel(bool notifyUser = false);
    // Paused time (overlay open, app in background) is not part of the run.
    void setPaused(bool paused);

    [[nodiscard]] State state() const;
    [[nodiscard]] double collectedSeconds() const;
    [[nodiscard]] std::optional<BenchmarkRecord> lastRecord() const;
    [[nodiscard]] std::string lastFile() const;

  private:
    BenchmarkRuntime() = default;
    BenchmarkRuntime(const BenchmarkRuntime&) = delete;
    BenchmarkRuntime& operator=(const BenchmarkRuntime&) = delete;

    void workerLoop();
    // Returns false when the session ended or reconnected and the run must stop.
    bool captureSample();
    void finish();

    mutable std::mutex m_mutex;
    std::atomic<bool> m_running{false};
    std::atomic<bool> m_paused{false};
    bool m_resumePending = false; // next sample starts a new counter segment
    std::thread m_worker;
    BenchmarkAccumulator m_accumulator{60};
    ActiveClock m_clock;
    StreamProfile m_profile;
    State m_state = State::Idle;
    std::optional<BenchmarkRecord> m_lastRecord;
    std::string m_lastFile;
};

} // namespace selene::benchmark
