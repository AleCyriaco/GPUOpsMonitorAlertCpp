#pragma once
#include <cstdint>
#include <vector>
#include <unordered_map>

namespace gpuops {

class GpuProcessMemCollector {
public:
    GpuProcessMemCollector();
    // Returns PID -> total_gpu_memory_bytes
    std::unordered_map<uint32_t, uint64_t> collect(const std::vector<uint32_t>& pids);

private:
    bool m_available = false;

#ifdef _WIN32
    struct AdapterLuid {
        uint32_t lowPart;
        int32_t highPart;
    };
    std::vector<AdapterLuid> m_adapterLuids;
    void* m_queryFunc = nullptr;
    void refreshAdapters();
#endif
};

} // namespace gpuops
