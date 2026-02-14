#pragma once
#include "models/types.h"
#include <vector>
#include <string>

namespace gpuops {

class DxgiCollector {
public:
    DxgiCollector();
    std::vector<GpuMetrics> collect(const std::vector<std::string>& nvidiaNames, uint32_t startId);
};

} // namespace gpuops
