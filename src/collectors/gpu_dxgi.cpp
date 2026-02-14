#include "collectors/gpu_dxgi.h"

#ifdef _WIN32
#include <windows.h>
#include <dxgi.h>
#include <algorithm>
#endif

namespace gpuops {

DxgiCollector::DxgiCollector() {}

std::vector<GpuMetrics> DxgiCollector::collect(
    const std::vector<std::string>& nvidiaNames, uint32_t startId)
{
    std::vector<GpuMetrics> gpus;
#ifdef _WIN32
    IDXGIFactory1* factory = nullptr;
    if (FAILED(CreateDXGIFactory1(__uuidof(IDXGIFactory1), (void**)&factory))) return gpus;

    UINT idx = 0;
    IDXGIAdapter1* adapter = nullptr;
    while (factory->EnumAdapters1(idx, &adapter) != DXGI_ERROR_NOT_FOUND) {
        DXGI_ADAPTER_DESC1 desc;
        if (SUCCEEDED(adapter->GetDesc1(&desc))) {
            // Skip software renderers
            if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) {
                adapter->Release();
                idx++;
                continue;
            }

            // Skip NVIDIA (already handled by NVML)
            if (desc.VendorId == 0x10DE) {
                adapter->Release();
                idx++;
                continue;
            }

            // Convert name
            char nameA[256];
            WideCharToMultiByte(CP_UTF8, 0, desc.Description, -1, nameA, sizeof(nameA), nullptr, nullptr);
            std::string name(nameA);

            // Skip if name matches any NVIDIA GPU
            bool skip = false;
            for (const auto& nvName : nvidiaNames) {
                if (name.find(nvName) != std::string::npos || nvName.find(name) != std::string::npos) {
                    skip = true;
                    break;
                }
            }
            if (skip) { adapter->Release(); idx++; continue; }

            GpuMetrics gpu;
            gpu.id = startId++;
            gpu.name = name;
            gpu.driver_version = "DXGI";

            // Determine vendor
            if (desc.VendorId == 0x8086) gpu.vendor = GpuVendor::Intel;
            else if (desc.VendorId == 0x1002) gpu.vendor = GpuVendor::Amd;
            else gpu.vendor = GpuVendor::Unknown;

            // Memory (dedicated or shared for iGPU)
            uint64_t dedicatedMB = desc.DedicatedVideoMemory / (1024 * 1024);
            uint64_t sharedMB = desc.SharedSystemMemory / (1024 * 1024);
            gpu.memory_total_mb = (dedicatedMB > 0) ? dedicatedMB : sharedMB;

            gpus.push_back(std::move(gpu));
        }
        adapter->Release();
        idx++;
    }
    factory->Release();
#endif
    return gpus;
}

} // namespace gpuops
