#pragma once
#include "models/types.h"
#include <vector>

namespace gpuops {

class NvidiaCollector {
public:
    NvidiaCollector();
    ~NvidiaCollector();

    bool isAvailable() const { return m_available; }
    std::vector<GpuMetrics> collect();
    size_t deviceCount();

private:
    std::vector<GpuProcess> collectGpuProcesses(unsigned int deviceIndex);
    std::string getProcessName(uint32_t pid);
    bool m_available = false;
};

} // namespace gpuops
