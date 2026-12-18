// Portado do Artemis-Switch (antoinebou12), GPLv3.
#include "BenchmarkRuntime.hpp"

#include "AVFrameHolder.hpp"
#include "BenchmarkFileStore.hpp"
#include "MoonlightSession.hpp"
#include "Settings.hpp"

#include <borealis.hpp>

#include <chrono>
#include <ctime>
#include <filesystem>

#ifdef __SWITCH__
#include <switch.h>
#endif

using namespace brls::literals;

#ifndef SELENE_VERSION
#define SELENE_VERSION "dev"
#endif

namespace selene::benchmark {
namespace {

std::string localTimestamp() {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    char buffer[32] = {};
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%S", &local);
    return buffer;
}

// Wi-Fi signal in bars (0-3); -1 when not on Wi-Fi or unknown.
int wifiSignalBars() {
#ifdef __SWITCH__
    NifmInternetConnectionType type = NifmInternetConnectionType_WiFi;
    u32 strength = 0;
    NifmInternetConnectionStatus status = NifmInternetConnectionStatus_ConnectingUnknown1;
    if (R_FAILED(nifmGetInternetConnectionStatus(&type, &strength, &status)))
        return -1;
    if (type != NifmInternetConnectionType_WiFi)
        return -1;
    return static_cast<int>(strength);
#else
    return -1;
#endif
}

void notifyCancelled() {
    brls::sync([] { brls::Application::notify("selene/performance/cancelled_notice"_i18n); });
}

} // namespace

BenchmarkRuntime& BenchmarkRuntime::instance() {
    static BenchmarkRuntime runtime;
    return runtime;
}

BenchmarkRuntime::~BenchmarkRuntime() { cancel(); }

bool BenchmarkRuntime::start(const StreamProfile& profile) {
    if (m_running.load())
        return false;
    if (m_worker.joinable())
        m_worker.join(); // previous run finished on its own

    {
        std::lock_guard lock(m_mutex);
        m_accumulator = BenchmarkAccumulator(profile.fps > 0 ? profile.fps : 60);
        m_clock.reset();
        m_resumePending = false;
        m_profile = profile;
        m_state = State::Running;
    }
    m_running.store(true);
    m_worker = std::thread([this] { workerLoop(); });
    return true;
}

void BenchmarkRuntime::cancel(bool notifyUser) {
    m_running.store(false);
    if (m_worker.joinable())
        m_worker.join();
    bool wasRunning = false;
    {
        std::lock_guard lock(m_mutex);
        wasRunning = m_state == State::Running;
        if (wasRunning)
            m_state = State::Cancelled;
    }
    if (wasRunning && notifyUser)
        notifyCancelled();
}

void BenchmarkRuntime::setPaused(bool paused) { m_paused.store(paused); }

BenchmarkRuntime::State BenchmarkRuntime::state() const {
    std::lock_guard lock(m_mutex);
    return m_state;
}

double BenchmarkRuntime::collectedSeconds() const {
    std::lock_guard lock(m_mutex);
    return m_accumulator.summarize().durationSeconds;
}

std::optional<BenchmarkRecord> BenchmarkRuntime::lastRecord() const {
    std::lock_guard lock(m_mutex);
    return m_lastRecord;
}

std::string BenchmarkRuntime::lastFile() const {
    std::lock_guard lock(m_mutex);
    return m_lastFile;
}

void BenchmarkRuntime::workerLoop() {
    while (m_running.load()) {
        if (!captureSample()) {
            {
                std::lock_guard lock(m_mutex);
                m_state = State::Cancelled;
            }
            m_running.store(false);
            notifyCancelled();
            break;
        }

        bool done = false;
        {
            std::lock_guard lock(m_mutex);
            done = m_accumulator.durationReached(kDurationSeconds);
        }
        if (done) {
            finish();
            m_running.store(false);
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(kSampleIntervalMs));
    }
}

bool BenchmarkRuntime::captureSample() {
    auto* session = MoonlightSession::activeSession();
    // Ended, or reconnecting: the decoder and queue counters restart, so the run
    // could not be compared with others. Stop it.
    if (!session || session->is_terminated() || !session->is_active())
        return false;

    const bool paused = m_paused.load();
    {
        std::lock_guard lock(m_mutex);
        m_clock.tick(LiGetMillis(), paused);
        if (paused)
            m_resumePending = true;
    }
    if (paused)
        return true;

    const auto* stats = session->session_stats();
    const auto& decode = stats->video_decode_stats;
    const auto& render = stats->video_render_stats;
    if (decode.total_received_frames == 0)
        return true; // no video yet: warm-up is not part of the run

    auto& holder = AVFrameHolder::instance();
    BenchmarkSample sample;
    sample.hostFps = decode.current_host_fps;
    sample.receivedFps = decode.current_received_fps;
    sample.decodedFps = decode.current_decoded_fps;
    sample.renderedFps = render.rendered_fps;
    sample.receiveMs = decode.current_receive_time;
    sample.decodeMs = decode.current_decoding_time;
    sample.decoderDelayMs = decode.current_decoder_delay;
    sample.renderMs = render.rendering_time;
    sample.gpuRenderMs = render.gpu_rendering_time;
    sample.frameLatencyMs = static_cast<float>(holder.getFrameCounter().latencyMs);
    sample.queueDepth = static_cast<float>(holder.getFrameQueueSize());
    sample.queueTarget = static_cast<float>(holder.getFrameQueueTargetDepth());
    sample.estimatedSourceFps = static_cast<float>(holder.getFrameQueueEstimatedSourceFps());
    uint32_t rtt = 0;
    uint32_t rttVariance = 0;
    if (LiGetEstimatedRttInfo(&rtt, &rttVariance)) {
        sample.rttMs = static_cast<float>(rtt);
        sample.rttVarianceMs = static_cast<float>(rttVariance);
    }
    sample.wifiSignalBars = wifiSignalBars();
    sample.totalReceivedFrames = decode.total_received_frames;
    sample.networkDroppedFrames = decode.network_dropped_frames;
    sample.queueUnderflows = holder.getFakeFrameStat();
    sample.queueSkippedFrames = holder.getFrameDropStat();
    sample.queueOverflowDrops = holder.getFrameQueueOverflowDropStat();
    sample.queuePacingSkips = holder.getFrameQueuePacingSkipStat();
    sample.queueResyncs = holder.getFrameQueuePlayoutResyncStat();
    sample.queueRepeatedFrames = holder.getFrameRepeatStat();

    std::lock_guard lock(m_mutex);
    sample.timestampMs = m_clock.activeMs();
    sample.segmentStart = m_resumePending || m_accumulator.empty();
    m_resumePending = false;
    m_accumulator.addSample(sample);
    return true;
}

void BenchmarkRuntime::finish() {
    BenchmarkRecord record;
    record.capturedAt = localTimestamp();
    record.seleneVersion = SELENE_VERSION;
    record.runtime = collectSwitchRuntimeMetadata();
    {
        std::lock_guard lock(m_mutex);
        record.profile = m_profile;
        record.summary = m_accumulator.summarize();
    }

    const auto directory = std::filesystem::path(Settings::instance().working_dir()) / "benchmarks";
    const auto saved = saveBenchmark(directory, record);

    {
        std::lock_guard lock(m_mutex);
        m_lastRecord = record;
        m_lastFile = saved ? saved->filename().string() : std::string();
        m_state = saved ? State::Saved : State::Failed;
    }

    brls::sync([ok = saved.has_value()] {
        brls::Application::notify(ok ? "selene/performance/saved"_i18n : "selene/performance/save_failed"_i18n);
    });
}

} // namespace selene::benchmark
