// Portado do Artemis-Switch (antoinebou12), GPLv3.
#include "BenchmarkExport.hpp"

#include <iomanip>
#include <locale>
#include <sstream>

namespace selene::benchmark {
namespace {

std::string jsonString(const std::string& value) {
    std::ostringstream out;
    out << '"';
    for (unsigned char c : value) {
        switch (c) {
        case '"': out << "\\\""; break;
        case '\\': out << "\\\\"; break;
        case '\b': out << "\\b"; break;
        case '\f': out << "\\f"; break;
        case '\n': out << "\\n"; break;
        case '\r': out << "\\r"; break;
        case '\t': out << "\\t"; break;
        default:
            if (c < 0x20)
                out << "\\u" << std::hex << std::setw(4) << std::setfill('0') << static_cast<int>(c) << std::dec
                    << std::setfill(' ');
            else
                out << static_cast<char>(c);
        }
    }
    out << '"';
    return out.str();
}

std::string csvField(const std::string& value) {
    if (value.find_first_of(",\"\r\n") == std::string::npos)
        return value;
    std::string escaped = "\"";
    for (char c : value) {
        if (c == '"')
            escaped += "\"\"";
        else if (c == '\r' || c == '\n')
            escaped += ' ';
        else
            escaped += c;
    }
    return escaped + "\"";
}

// Number formatting that never depends on the console or PC locale.
std::string num(double value, int decimals = 3) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << std::fixed << std::setprecision(decimals) << value;
    return out.str();
}

std::string distribution(const DistributionSummary& d) {
    return "{\"mean\":" + num(d.mean) + ",\"p01\":" + num(d.p01) + ",\"median\":" + num(d.median) + ",\"p95\":" + num(d.p95) +
           ",\"p99\":" + num(d.p99) + ",\"min\":" + num(d.min) + ",\"max\":" + num(d.max) + "}";
}

} // namespace

std::string toJson(const BenchmarkRecord& r) {
    const auto& p = r.profile;
    const auto& d = r.runtime;
    const auto& s = r.summary;
    std::ostringstream out;
    out << "{\n";
    out << "  \"schema\": 3,\n";
    out << "  \"captured_at\": " << jsonString(r.capturedAt) << ",\n";
    out << "  \"selene_version\": " << jsonString(r.seleneVersion) << ",\n";
    out << "  \"profile\": {\"width\": " << p.width << ", \"height\": " << p.height << ", \"fps\": " << p.fps
        << ", \"bitrate_kbps\": " << p.bitrateKbps << ", \"packet_size\": " << p.packetSize
        << ", \"codec\": " << jsonString(p.codec) << ", \"latency_mode\": " << jsonString(p.latencyMode) << "},\n";
    const auto& img = p.image;
    out << "  \"image\": {\"downscale\": " << jsonString(img.downscale)
        << ", \"upscaling\": " << (img.upscaling ? "true" : "false") << ", \"rcas\": " << (img.rcas ? "true" : "false")
        << ", \"rcas_strength\": " << img.rcasStrengthPercent
        << ", \"dithering\": " << (img.dithering ? "true" : "false")
        << ", \"dithering_strength\": " << img.ditheringStrength
        << ", \"color_range\": " << jsonString(img.colorRangeFull ? "full" : "limited") << "},\n";
    out << "  \"device\": {\"operation_mode\": " << jsonString(d.operationMode)
        << ", \"battery_percent\": " << d.batteryPercent << ", \"charging\": " << (d.charging ? "true" : "false")
        << ", \"cpu_mhz\": " << d.cpuMHz << ", \"gpu_mhz\": " << d.gpuMHz << ", \"mem_mhz\": " << d.memMHz
        << ", \"debug_view\": " << (d.debugViewEnabled ? "true" : "false")
        << ", \"stats_overlay\": " << jsonString(d.statsOverlay) << "},\n";
    out << "  \"summary\": {\n";
    out << "    \"sample_count\": " << s.sampleCount << ",\n";
    out << "    \"duration_seconds\": " << num(s.durationSeconds) << ",\n";
    out << "    \"stability_score\": " << num(s.stabilityScore, 1) << ",\n";
    out << "    \"host_fps\": " << distribution(s.hostFps) << ",\n";
    out << "    \"received_fps\": " << distribution(s.receivedFps) << ",\n";
    out << "    \"decoded_fps\": " << distribution(s.decodedFps) << ",\n";
    out << "    \"rendered_fps\": " << distribution(s.renderedFps) << ",\n";
    out << "    \"estimated_source_fps\": " << distribution(s.estimatedSourceFps) << ",\n";
    out << "    \"receive_ms\": " << distribution(s.receiveMs) << ",\n";
    out << "    \"decode_ms\": " << distribution(s.decodeMs) << ",\n";
    out << "    \"decoder_delay_ms\": " << distribution(s.decoderDelayMs) << ",\n";
    out << "    \"render_ms\": " << distribution(s.renderMs) << ",\n";
    out << "    \"gpu_render_ms\": " << distribution(s.gpuRenderMs) << ",\n";
    out << "    \"client_processing_ms\": " << distribution(s.clientProcessingMs) << ",\n";
    out << "    \"frame_latency_ms\": " << distribution(s.frameLatencyMs) << ",\n";
    out << "    \"queue_depth\": " << distribution(s.queueDepth) << ",\n";
    out << "    \"rtt_ms\": " << distribution(s.rttMs) << ",\n";
    out << "    \"rtt_variance_ms\": " << distribution(s.rttVarianceMs) << ",\n";
    out << "    \"wifi_signal_min\": " << s.wifiSignalMin << ",\n";
    out << "    \"wifi_signal_mean\": " << num(s.wifiSignalMean, 2) << ",\n";
    out << "    \"received_frames\": " << s.receivedFrames << ",\n";
    out << "    \"network_dropped_frames\": " << s.networkDroppedFrames << ",\n";
    out << "    \"network_drop_percent\": " << num(s.networkDropPercent, 4) << ",\n";
    out << "    \"queue_underflows\": " << s.queueUnderflows << ",\n";
    out << "    \"queue_skipped_frames\": " << s.queueSkippedFrames << ",\n";
    out << "    \"queue_overflow_drops\": " << s.queueOverflowDrops << ",\n";
    out << "    \"queue_pacing_skips\": " << s.queuePacingSkips << ",\n";
    out << "    \"queue_resyncs\": " << s.queueResyncs << ",\n";
    out << "    \"queue_repeated_frames\": " << s.queueRepeatedFrames << "\n";
    out << "  }\n";
    out << "}\n";
    return out.str();
}

std::string csvHeader() {
    return "schema,captured_at,selene_version,operation_mode,width,height,fps,bitrate_kbps,codec,packet_size,"
           "cpu_mhz,gpu_mhz,mem_mhz,debug_view,duration_s,stability_score,rendered_fps_mean,rendered_fps_low1,"
           "host_fps_mean,network_drop_percent,receive_ms_p99,decode_ms_p99,render_ms_p99,"
           "client_processing_ms_p99,rtt_ms_mean,rtt_ms_p95,wifi_signal_min,queue_underflows,"
           "queue_skipped_frames,queue_overflow_drops,queue_pacing_skips,queue_resyncs,stats_overlay,battery_percent,"
           "charging,gpu_render_ms_mean,gpu_render_ms_p99,downscale,upscaling,rcas,rcas_strength,dithering,dithering_strength,color_range,"
           "latency_mode,frame_latency_ms_mean,frame_latency_ms_p99,queue_repeated_frames";
}

std::string toCsvRow(const BenchmarkRecord& r) {
    const auto& p = r.profile;
    const auto& d = r.runtime;
    const auto& s = r.summary;
    std::ostringstream out;
    out << 3 << ',' << csvField(r.capturedAt) << ',' << csvField(r.seleneVersion) << ',' << csvField(d.operationMode) << ','
        << p.width << ',' << p.height << ',' << p.fps << ',' << p.bitrateKbps << ',' << csvField(p.codec) << ','
        << p.packetSize << ',' << d.cpuMHz << ',' << d.gpuMHz << ',' << d.memMHz << ','
        << (d.debugViewEnabled ? 1 : 0) << ',' << num(s.durationSeconds, 1) << ',' << num(s.stabilityScore, 1)
        << ',' << num(s.renderedFps.mean, 2) << ',' << num(s.renderedFps.p01, 2) << ',' << num(s.hostFps.mean, 2)
        << ',' << num(s.networkDropPercent, 4) << ',' << num(s.receiveMs.p99, 2) << ',' << num(s.decodeMs.p99, 2)
        << ',' << num(s.renderMs.p99, 2) << ',' << num(s.clientProcessingMs.p99, 2) << ','
        << num(s.rttMs.mean, 2) << ',' << num(s.rttMs.p95, 2) << ',' << s.wifiSignalMin << ','
        << s.queueUnderflows << ',' << s.queueSkippedFrames << ',' << s.queueOverflowDrops << ','
        << s.queuePacingSkips << ',' << s.queueResyncs << ',' << csvField(d.statsOverlay) << ',' << d.batteryPercent
        << ',' << (d.charging ? 1 : 0) << ',' << num(s.gpuRenderMs.mean, 2) << ',' << num(s.gpuRenderMs.p99, 2)
        << ',' << csvField(p.image.downscale) << ',' << (p.image.upscaling ? 1 : 0)
        << ',' << (p.image.rcas ? 1 : 0) << ',' << p.image.rcasStrengthPercent << ',' << (p.image.dithering ? 1 : 0)
        << ',' << p.image.ditheringStrength << ',' << (p.image.colorRangeFull ? "full" : "limited")
        << ',' << csvField(p.latencyMode) << ',' << num(s.frameLatencyMs.mean, 2) << ','
        << num(s.frameLatencyMs.p99, 2) << ',' << s.queueRepeatedFrames;
    return out.str();
}

} // namespace selene::benchmark
