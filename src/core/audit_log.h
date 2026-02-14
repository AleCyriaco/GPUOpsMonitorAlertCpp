#pragma once
#include "models/types.h"
#include <deque>
#include <string>

namespace gpuops {

class AuditLog {
public:
    AuditLog() = default;

    void log(const std::string& action, const std::string& target,
             const std::string& result, const std::string& details = "");

    const std::deque<AuditLogEntry>& entries() const { return m_entries; }
    size_t size() const { return m_entries.size(); }

private:
    std::deque<AuditLogEntry> m_entries;
    static constexpr size_t MAX_ENTRIES = 200;
};

} // namespace gpuops
