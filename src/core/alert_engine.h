#pragma once
#include "models/types.h"
#include <vector>
#include <deque>
#include <mutex>

namespace gpuops {

class AlertEngine {
public:
    AlertEngine();

    void evaluate(const MetricsSnapshot& snapshot);
    void addRule(const AlertRule& rule);
    void removeRule(const std::string& id);
    void toggleRule(const std::string& id, bool enabled);
    void clearHistory();

    std::vector<AlertRule>& rules() { return m_rules; }
    const std::vector<AlertRule>& rules() const { return m_rules; }
    const std::deque<AlertEntry>& history() const { return m_history; }

    void setRules(std::vector<AlertRule> rules) { m_rules = std::move(rules); }

private:
    bool evaluateCondition(double value, ComparisonOperator op, double threshold);
    AlertSeverity classifySeverity(AlertMetric metric, double value);

    std::vector<AlertRule> m_rules;
    std::deque<AlertEntry> m_history;
    static constexpr size_t MAX_HISTORY = 500;
};

} // namespace gpuops
