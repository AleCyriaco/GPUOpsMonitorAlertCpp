#include "core/audit_log.h"
#include <chrono>

namespace gpuops {

void AuditLog::log(const std::string& action, const std::string& target,
                   const std::string& result, const std::string& details) {
    AuditLogEntry entry;
    entry.timestamp = std::chrono::system_clock::now();
    entry.action = action;
    entry.target = target;
    entry.result = result;
    entry.details = details;

    m_entries.push_front(entry);
    while (m_entries.size() > MAX_ENTRIES) {
        m_entries.pop_back();
    }
}

} // namespace gpuops
