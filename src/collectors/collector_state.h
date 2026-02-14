#pragma once
#include "models/types.h"
#include "collectors/gpu_nvidia.h"
#include "collectors/gpu_dxgi.h"
#include "collectors/gpu_process_mem.h"
#include "collectors/host_collector.h"
#include "collectors/process_collector.h"

namespace gpuops {

class CollectorState {
public:
    CollectorState();

    MetricsSnapshot collectSnapshot();
    std::vector<ProcessInfo> collectProcesses();
    size_t gpuCount();

private:
    NvidiaCollector m_nvidia;
    DxgiCollector m_dxgi;
    GpuProcessMemCollector m_gpuProcessMem;
    HostCollector m_host;
    ProcessCollector m_process;
};

} // namespace gpuops
