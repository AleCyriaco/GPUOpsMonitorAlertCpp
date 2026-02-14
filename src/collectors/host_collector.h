#pragma once
#include "models/types.h"

namespace gpuops {

class HostCollector {
public:
    HostCollector();
    HostMetrics collect();

private:
    std::string m_hostname;
    std::string m_osName;
    uint64_t m_prevRx = 0;
    uint64_t m_prevTx = 0;
    bool m_firstCollection = true;

#ifdef _WIN32
    void* m_cpuQuery = nullptr;
    void* m_cpuCounter = nullptr;
#endif
};

} // namespace gpuops
