#pragma once
#include "models/types.h"
#include <vector>
#include <unordered_map>

namespace gpuops {

class ProcessCollector {
public:
    ProcessCollector();
    std::vector<ProcessInfo> collect(
        const std::unordered_map<uint32_t, std::pair<std::optional<uint64_t>, std::optional<uint32_t>>>& gpuMap);

private:
    uint64_t m_totalMemoryBytes = 0;
};

} // namespace gpuops
