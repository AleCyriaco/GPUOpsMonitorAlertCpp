#include "collectors/collector_state.h"
#include <chrono>
#include <fstream>

static void dbg(const std::string& msg) {
    static std::ofstream f("C:\\Users\\max\\GPU Ops Monitor\\v2\\v2cpp\\build\\collector.log",
                           std::ios::app);
    f << msg << std::endl;
    f.flush();
}

namespace gpuops {

CollectorState::CollectorState() {
    dbg("CollectorState created. NVML available: " + std::string(m_nvidia.isAvailable() ? "YES" : "NO"));
}

MetricsSnapshot CollectorState::collectSnapshot() {
    MetricsSnapshot snapshot;
    snapshot.collected_at = std::chrono::system_clock::now();

    // Collect NVIDIA GPUs
    auto nvidiaGpus = m_nvidia.collect();
    dbg("NVML GPUs: " + std::to_string(nvidiaGpus.size()));
    for (auto& gpu : nvidiaGpus) {
        dbg("  GPU " + std::to_string(gpu.id) + ": " + gpu.name +
            " procs=" + std::to_string(gpu.processes.size()));
        for (const auto& p : gpu.processes) {
            dbg("    PID " + std::to_string(p.pid) + " " + p.name +
                " mem=" + (p.gpu_memory_mb ? std::to_string(*p.gpu_memory_mb) + "MB" : "NONE"));
        }
        snapshot.gpus.push_back(std::move(gpu));
    }

    // Collect DXGI GPUs (Intel iGPU, AMD APU, etc.) — skip NVIDIA
    std::vector<std::string> nvidiaNames;
    for (const auto& g : snapshot.gpus) {
        nvidiaNames.push_back(g.name);
    }
    auto dxgiGpus = m_dxgi.collect(nvidiaNames, static_cast<uint32_t>(snapshot.gpus.size()));
    dbg("DXGI GPUs: " + std::to_string(dxgiGpus.size()));
    for (auto& gpu : dxgiGpus) {
        snapshot.gpus.push_back(std::move(gpu));
    }

    // Enrich GPU processes with D3DKMT memory when NVML reports Unavailable
    for (auto& gpu : snapshot.gpus) {
        std::vector<uint32_t> pidsWithoutMem;
        for (const auto& proc : gpu.processes) {
            if (!proc.gpu_memory_mb.has_value()) {
                pidsWithoutMem.push_back(proc.pid);
            }
        }
        dbg("GPU " + std::to_string(gpu.id) + ": " + std::to_string(pidsWithoutMem.size()) + " procs need D3DKMT");
        if (!pidsWithoutMem.empty()) {
            auto d3dktmMem = m_gpuProcessMem.collect(pidsWithoutMem);
            dbg("  D3DKMT returned data for " + std::to_string(d3dktmMem.size()) + " procs");
            for (auto& proc : gpu.processes) {
                if (!proc.gpu_memory_mb.has_value()) {
                    auto it = d3dktmMem.find(proc.pid);
                    if (it != d3dktmMem.end()) {
                        proc.gpu_memory_mb = it->second / (1024 * 1024);
                        dbg("  Enriched PID " + std::to_string(proc.pid) + " -> " +
                            std::to_string(*proc.gpu_memory_mb) + "MB");
                    }
                }
            }
        }
    }

    // Collect host metrics
    snapshot.host = m_host.collect();

    return snapshot;
}

std::vector<ProcessInfo> CollectorState::collectProcesses() {
    // Build GPU process map from NVIDIA data
    std::unordered_map<uint32_t, std::pair<std::optional<uint64_t>, std::optional<uint32_t>>> gpuMap;
    auto nvidiaGpus = m_nvidia.collect();
    for (const auto& gpu : nvidiaGpus) {
        for (const auto& proc : gpu.processes) {
            gpuMap[proc.pid] = {proc.gpu_memory_mb, gpu.id};
        }
    }

    auto processes = m_process.collect(gpuMap);

    // Enrich with D3DKMT for processes without GPU memory
    std::vector<uint32_t> pidsWithoutMem;
    for (const auto& p : processes) {
        if (!p.gpu_memory_mb.has_value()) {
            pidsWithoutMem.push_back(p.pid);
        }
    }
    if (!pidsWithoutMem.empty()) {
        auto d3dktmMem = m_gpuProcessMem.collect(pidsWithoutMem);
        for (auto& proc : processes) {
            if (!proc.gpu_memory_mb.has_value()) {
                auto it = d3dktmMem.find(proc.pid);
                if (it != d3dktmMem.end()) {
                    proc.gpu_memory_mb = it->second / (1024 * 1024);
                }
            }
        }
    }

    return processes;
}

size_t CollectorState::gpuCount() {
    return m_nvidia.deviceCount();
}

} // namespace gpuops
