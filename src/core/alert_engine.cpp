#include "core/alert_engine.h"
#include <algorithm>
#include <cmath>

namespace gpuops {

AlertEngine::AlertEngine() {
    // Default rules
    AlertRule tempRule;
    tempRule.id = "default-temp";
    tempRule.metric = AlertMetric::GpuTemperature;
    tempRule.op = ComparisonOperator::GreaterThan;
    tempRule.threshold = 85.0;
    tempRule.duration_minutes = 2;
    tempRule.enabled = true;
    m_rules.push_back(tempRule);

    AlertRule memRule;
    memRule.id = "default-mem";
    memRule.metric = AlertMetric::GpuMemoryPercent;
    memRule.op = ComparisonOperator::GreaterThan;
    memRule.threshold = 95.0;
    memRule.duration_minutes = 5;
    memRule.enabled = true;
    m_rules.push_back(memRule);
}

void AlertEngine::evaluate(const MetricsSnapshot& snapshot) {
    for (const auto& rule : m_rules) {
        if (!rule.enabled) continue;

        // Extract values based on metric type
        std::vector<std::pair<std::optional<uint32_t>, double>> values;

        switch (rule.metric) {
        case AlertMetric::CpuUsage:
            values.push_back({std::nullopt, snapshot.host.cpu_usage_percent});
            break;
        case AlertMetric::MemoryUsage:
            if (snapshot.host.memory_total_mb > 0) {
                double pct = (double)snapshot.host.memory_used_mb / (double)snapshot.host.memory_total_mb * 100.0;
                values.push_back({std::nullopt, pct});
            }
            break;
        default:
            for (const auto& gpu : snapshot.gpus) {
                double val = 0.0;
                bool hasVal = false;
                switch (rule.metric) {
                case AlertMetric::GpuTemperature:
                    if (gpu.temperature_celsius) { val = *gpu.temperature_celsius; hasVal = true; }
                    break;
                case AlertMetric::GpuUtilization:
                    if (gpu.utilization_percent) { val = *gpu.utilization_percent; hasVal = true; }
                    break;
                case AlertMetric::GpuMemoryPercent:
                    if (gpu.memory_used_mb && gpu.memory_total_mb && *gpu.memory_total_mb > 0) {
                        val = (double)*gpu.memory_used_mb / (double)*gpu.memory_total_mb * 100.0;
                        hasVal = true;
                    }
                    break;
                case AlertMetric::GpuPower:
                    if (gpu.power_draw_watts) { val = *gpu.power_draw_watts; hasVal = true; }
                    break;
                default: break;
                }
                if (hasVal) values.push_back({gpu.id, val});
            }
            break;
        }

        for (const auto& [gpuId, val] : values) {
            if (evaluateCondition(val, rule.op, rule.threshold)) {
                AlertEntry entry;
                entry.severity = classifySeverity(rule.metric, val);
                entry.gpu_id = gpuId;
                entry.fired_at = std::chrono::system_clock::now();

                std::string metricStr = alertMetricToString(rule.metric);
                std::string unit = alertMetricUnit(rule.metric);
                entry.message = metricStr + " " + comparisonOpToString(rule.op) + " " +
                                std::to_string((int)rule.threshold) + unit +
                                " (current: " + std::to_string((int)val) + unit + ")";
                if (gpuId) {
                    entry.message = "GPU " + std::to_string(*gpuId) + ": " + entry.message;
                }

                m_history.push_front(entry);
                if (m_history.size() > MAX_HISTORY) {
                    m_history.pop_back();
                }
            }
        }
    }
}

bool AlertEngine::evaluateCondition(double value, ComparisonOperator op, double threshold) {
    switch (op) {
    case ComparisonOperator::GreaterThan: return value > threshold;
    case ComparisonOperator::LessThan:    return value < threshold;
    case ComparisonOperator::Equals:      return std::abs(value - threshold) < 0.01;
    case ComparisonOperator::NotEquals:   return std::abs(value - threshold) >= 0.01;
    }
    return false;
}

AlertSeverity AlertEngine::classifySeverity(AlertMetric metric, double value) {
    if (metric == AlertMetric::GpuTemperature && value >= 90.0) return AlertSeverity::Critical;
    if (metric == AlertMetric::GpuMemoryPercent && value >= 95.0) return AlertSeverity::Critical;
    return AlertSeverity::Warning;
}

void AlertEngine::addRule(const AlertRule& rule) {
    m_rules.push_back(rule);
}

void AlertEngine::removeRule(const std::string& id) {
    m_rules.erase(std::remove_if(m_rules.begin(), m_rules.end(),
                                 [&](const AlertRule& r) { return r.id == id; }),
                  m_rules.end());
}

void AlertEngine::toggleRule(const std::string& id, bool enabled) {
    for (auto& r : m_rules) {
        if (r.id == id) { r.enabled = enabled; break; }
    }
}

void AlertEngine::clearHistory() {
    m_history.clear();
}

} // namespace gpuops
