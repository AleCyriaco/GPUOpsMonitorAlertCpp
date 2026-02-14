#pragma once
#include <string>
#include <vector>
#include <optional>
#include <cstdint>
#include <chrono>
#include <deque>
#include <unordered_map>

namespace gpuops {

enum class GpuVendor { Nvidia, Amd, Intel, Unknown };

inline std::string vendorToString(GpuVendor v) {
    switch (v) {
        case GpuVendor::Nvidia: return "NVIDIA";
        case GpuVendor::Amd:    return "AMD";
        case GpuVendor::Intel:  return "INTEL";
        default:                return "UNKNOWN";
    }
}

struct GpuProcess {
    uint32_t pid = 0;
    std::string name;
    std::optional<uint64_t> gpu_memory_mb;
};

struct GpuMetrics {
    uint32_t id = 0;
    std::string name;
    GpuVendor vendor = GpuVendor::Unknown;
    std::string driver_version;
    std::optional<uint32_t> pcie_gen;
    std::optional<uint32_t> pcie_width;
    std::optional<float> utilization_percent;
    std::optional<uint64_t> memory_used_mb;
    std::optional<uint64_t> memory_total_mb;
    std::optional<uint32_t> temperature_celsius;
    std::optional<float> power_draw_watts;
    std::optional<float> power_limit_watts;
    std::optional<uint32_t> fan_speed_percent;
    std::vector<GpuProcess> processes;
};

struct HostMetrics {
    std::string hostname;
    std::string os;
    float cpu_usage_percent = 0.0f;
    int cpu_count = 0;
    uint64_t memory_used_mb = 0;
    uint64_t memory_total_mb = 0;
    double disk_used_gb = 0.0;
    double disk_total_gb = 0.0;
    uint64_t network_rx_bytes_sec = 0;
    uint64_t network_tx_bytes_sec = 0;
    uint64_t uptime_seconds = 0;
};

struct ProcessInfo {
    uint32_t pid = 0;
    std::string name;
    std::string command;
    std::string user;
    float cpu_percent = 0.0f;
    float memory_percent = 0.0f;
    uint64_t memory_mb = 0;
    std::optional<uint64_t> gpu_memory_mb;
    std::optional<uint32_t> gpu_id;
    std::string status;
};

struct MetricsSnapshot {
    HostMetrics host;
    std::vector<GpuMetrics> gpus;
    std::chrono::system_clock::time_point collected_at;
};

// Alert system types
enum class AlertSeverity { Info, Warning, Critical };
enum class AlertMetric { GpuTemperature, GpuUtilization, GpuMemoryPercent, GpuPower, CpuUsage, MemoryUsage };
enum class ComparisonOperator { GreaterThan, LessThan, Equals, NotEquals };

inline std::string alertMetricToString(AlertMetric m) {
    switch (m) {
        case AlertMetric::GpuTemperature:   return "GPU Temperature";
        case AlertMetric::GpuUtilization:   return "GPU Utilization";
        case AlertMetric::GpuMemoryPercent: return "GPU Memory %";
        case AlertMetric::GpuPower:         return "GPU Power";
        case AlertMetric::CpuUsage:         return "CPU Usage";
        case AlertMetric::MemoryUsage:      return "Memory Usage";
    }
    return "Unknown";
}

inline std::string alertMetricUnit(AlertMetric m) {
    switch (m) {
        case AlertMetric::GpuTemperature: return "\u00B0C";
        case AlertMetric::GpuPower:       return "W";
        default:                          return "%";
    }
}

inline std::string comparisonOpToString(ComparisonOperator op) {
    switch (op) {
        case ComparisonOperator::GreaterThan: return ">";
        case ComparisonOperator::LessThan:    return "<";
        case ComparisonOperator::Equals:      return "==";
        case ComparisonOperator::NotEquals:   return "!=";
    }
    return "?";
}

struct AlertRule {
    std::string id;
    AlertMetric metric = AlertMetric::GpuTemperature;
    ComparisonOperator op = ComparisonOperator::GreaterThan;
    double threshold = 0.0;
    uint32_t duration_minutes = 0;
    bool enabled = true;
};

struct AlertEntry {
    AlertSeverity severity = AlertSeverity::Warning;
    std::string message;
    std::optional<uint32_t> gpu_id;
    std::chrono::system_clock::time_point fired_at;
};

struct AuditLogEntry {
    std::chrono::system_clock::time_point timestamp;
    std::string action;
    std::string target;
    std::string result;
    std::string details;
};

struct HistoryPoint {
    std::chrono::system_clock::time_point time;
    double cpu_util = 0.0;
    double memory_percent = 0.0;
    std::vector<double> gpu_util;
    std::vector<double> gpu_temp;
    std::vector<double> gpu_mem_percent;
};

struct AppSettings {
    bool dark_mode = true;
    int refresh_interval_secs = 2;
    int process_limit = 200;
    bool show_system_processes = false;
    std::string webhook_url;
    int history_retention_hours = 24;
    bool gpu_disconnect_detection = true;
    int disconnect_threshold_ticks = 3;
};

// GPU presence tracking
struct GpuPresenceInfo {
    uint32_t gpu_id = 0;
    std::string name;
    std::chrono::system_clock::time_point first_seen;
    std::chrono::system_clock::time_point last_seen;
    bool is_present = true;
    uint32_t disconnect_count = 0;
};

} // namespace gpuops
