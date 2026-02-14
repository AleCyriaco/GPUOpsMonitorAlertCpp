#include "collectors/gpu_nvidia.h"

#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#include <climits>
#include <cstring>

// ── NVML types and constants (from nvml.h) ──
typedef int nvmlReturn_t;
constexpr int NVML_SUCCESS = 0;
constexpr int NVML_ERROR_INSUFFICIENT_SIZE = 7;

struct nvmlDevice_st;
typedef nvmlDevice_st* nvmlDevice_t;

struct nvmlUtilization_t { unsigned int gpu; unsigned int memory; };
struct nvmlMemory_t { unsigned long long total; unsigned long long free; unsigned long long used; };

struct nvmlProcessInfo_t {
    unsigned int pid;
    unsigned long long usedGpuMemory;
    unsigned int gpuInstanceId;
    unsigned int computeInstanceId;
};

enum nvmlTemperatureSensors_t { NVML_TEMPERATURE_GPU = 0 };

// ── Function pointer types ──
typedef nvmlReturn_t (*pfn_nvmlInit_v2)();
typedef nvmlReturn_t (*pfn_nvmlShutdown)();
typedef nvmlReturn_t (*pfn_nvmlDeviceGetCount_v2)(unsigned int*);
typedef nvmlReturn_t (*pfn_nvmlDeviceGetHandleByIndex_v2)(unsigned int, nvmlDevice_t*);
typedef nvmlReturn_t (*pfn_nvmlDeviceGetName)(nvmlDevice_t, char*, unsigned int);
typedef nvmlReturn_t (*pfn_nvmlSystemGetDriverVersion)(char*, unsigned int);
typedef nvmlReturn_t (*pfn_nvmlDeviceGetUtilizationRates)(nvmlDevice_t, nvmlUtilization_t*);
typedef nvmlReturn_t (*pfn_nvmlDeviceGetMemoryInfo)(nvmlDevice_t, nvmlMemory_t*);
typedef nvmlReturn_t (*pfn_nvmlDeviceGetTemperature)(nvmlDevice_t, nvmlTemperatureSensors_t, unsigned int*);
typedef nvmlReturn_t (*pfn_nvmlDeviceGetPowerUsage)(nvmlDevice_t, unsigned int*);
typedef nvmlReturn_t (*pfn_nvmlDeviceGetEnforcedPowerLimit)(nvmlDevice_t, unsigned int*);
typedef nvmlReturn_t (*pfn_nvmlDeviceGetFanSpeed)(nvmlDevice_t, unsigned int*);
typedef nvmlReturn_t (*pfn_nvmlDeviceGetCurrPcieLinkGeneration)(nvmlDevice_t, unsigned int*);
typedef nvmlReturn_t (*pfn_nvmlDeviceGetCurrPcieLinkWidth)(nvmlDevice_t, unsigned int*);
typedef nvmlReturn_t (*pfn_nvmlDeviceGetComputeRunningProcesses_v3)(nvmlDevice_t, unsigned int*, nvmlProcessInfo_t*);
typedef nvmlReturn_t (*pfn_nvmlDeviceGetGraphicsRunningProcesses_v3)(nvmlDevice_t, unsigned int*, nvmlProcessInfo_t*);

// ── NVML function table ──
static struct NvmlApi {
    HMODULE lib = nullptr;
    pfn_nvmlInit_v2 Init = nullptr;
    pfn_nvmlShutdown Shutdown = nullptr;
    pfn_nvmlDeviceGetCount_v2 DeviceGetCount = nullptr;
    pfn_nvmlDeviceGetHandleByIndex_v2 DeviceGetHandleByIndex = nullptr;
    pfn_nvmlDeviceGetName DeviceGetName = nullptr;
    pfn_nvmlSystemGetDriverVersion SystemGetDriverVersion = nullptr;
    pfn_nvmlDeviceGetUtilizationRates DeviceGetUtilizationRates = nullptr;
    pfn_nvmlDeviceGetMemoryInfo DeviceGetMemoryInfo = nullptr;
    pfn_nvmlDeviceGetTemperature DeviceGetTemperature = nullptr;
    pfn_nvmlDeviceGetPowerUsage DeviceGetPowerUsage = nullptr;
    pfn_nvmlDeviceGetEnforcedPowerLimit DeviceGetEnforcedPowerLimit = nullptr;
    pfn_nvmlDeviceGetFanSpeed DeviceGetFanSpeed = nullptr;
    pfn_nvmlDeviceGetCurrPcieLinkGeneration DeviceGetCurrPcieLinkGeneration = nullptr;
    pfn_nvmlDeviceGetCurrPcieLinkWidth DeviceGetCurrPcieLinkWidth = nullptr;
    pfn_nvmlDeviceGetComputeRunningProcesses_v3 DeviceGetComputeRunningProcesses = nullptr;
    pfn_nvmlDeviceGetGraphicsRunningProcesses_v3 DeviceGetGraphicsRunningProcesses = nullptr;

    bool load() {
        lib = LoadLibraryA("nvml.dll");
        if (!lib) {
            // Try NVIDIA's default location
            lib = LoadLibraryA("C:\\Windows\\System32\\nvml.dll");
        }
        if (!lib) return false;

        auto get = [this](const char* name) { return GetProcAddress(lib, name); };

        Init = (pfn_nvmlInit_v2)get("nvmlInit_v2");
        Shutdown = (pfn_nvmlShutdown)get("nvmlShutdown");
        DeviceGetCount = (pfn_nvmlDeviceGetCount_v2)get("nvmlDeviceGetCount_v2");
        DeviceGetHandleByIndex = (pfn_nvmlDeviceGetHandleByIndex_v2)get("nvmlDeviceGetHandleByIndex_v2");
        DeviceGetName = (pfn_nvmlDeviceGetName)get("nvmlDeviceGetName");
        SystemGetDriverVersion = (pfn_nvmlSystemGetDriverVersion)get("nvmlSystemGetDriverVersion");
        DeviceGetUtilizationRates = (pfn_nvmlDeviceGetUtilizationRates)get("nvmlDeviceGetUtilizationRates");
        DeviceGetMemoryInfo = (pfn_nvmlDeviceGetMemoryInfo)get("nvmlDeviceGetMemoryInfo");
        DeviceGetTemperature = (pfn_nvmlDeviceGetTemperature)get("nvmlDeviceGetTemperature");
        DeviceGetPowerUsage = (pfn_nvmlDeviceGetPowerUsage)get("nvmlDeviceGetPowerUsage");
        DeviceGetEnforcedPowerLimit = (pfn_nvmlDeviceGetEnforcedPowerLimit)get("nvmlDeviceGetEnforcedPowerLimit");
        DeviceGetFanSpeed = (pfn_nvmlDeviceGetFanSpeed)get("nvmlDeviceGetFanSpeed");
        DeviceGetCurrPcieLinkGeneration = (pfn_nvmlDeviceGetCurrPcieLinkGeneration)get("nvmlDeviceGetCurrPcieLinkGeneration");
        DeviceGetCurrPcieLinkWidth = (pfn_nvmlDeviceGetCurrPcieLinkWidth)get("nvmlDeviceGetCurrPcieLinkWidth");
        DeviceGetComputeRunningProcesses = (pfn_nvmlDeviceGetComputeRunningProcesses_v3)get("nvmlDeviceGetComputeRunningProcesses_v3");
        DeviceGetGraphicsRunningProcesses = (pfn_nvmlDeviceGetGraphicsRunningProcesses_v3)get("nvmlDeviceGetGraphicsRunningProcesses_v3");

        return Init && Shutdown && DeviceGetCount && DeviceGetHandleByIndex;
    }
} nvml;

#endif // _WIN32

namespace gpuops {

NvidiaCollector::NvidiaCollector() {
#ifdef _WIN32
    if (nvml.load()) {
        if (nvml.Init() == NVML_SUCCESS) {
            m_available = true;
        }
    }
#endif
}

NvidiaCollector::~NvidiaCollector() {
#ifdef _WIN32
    if (m_available && nvml.Shutdown) {
        nvml.Shutdown();
    }
#endif
}

size_t NvidiaCollector::deviceCount() {
#ifdef _WIN32
    if (!m_available) return 0;
    unsigned int count = 0;
    nvml.DeviceGetCount(&count);
    return static_cast<size_t>(count);
#else
    return 0;
#endif
}

std::vector<GpuMetrics> NvidiaCollector::collect() {
    std::vector<GpuMetrics> gpus;
#ifdef _WIN32
    if (!m_available) return gpus;

    unsigned int devCount = 0;
    if (nvml.DeviceGetCount(&devCount) != NVML_SUCCESS) return gpus;

    char driverVersion[256] = "unknown";
    if (nvml.SystemGetDriverVersion)
        nvml.SystemGetDriverVersion(driverVersion, sizeof(driverVersion));

    for (unsigned int i = 0; i < devCount; ++i) {
        nvmlDevice_t device;
        if (nvml.DeviceGetHandleByIndex(i, &device) != NVML_SUCCESS) continue;

        GpuMetrics gpu;
        gpu.id = i;
        gpu.vendor = GpuVendor::Nvidia;
        gpu.driver_version = driverVersion;

        char name[256];
        if (nvml.DeviceGetName && nvml.DeviceGetName(device, name, sizeof(name)) == NVML_SUCCESS) {
            gpu.name = name;
        } else {
            gpu.name = "GPU " + std::to_string(i);
        }

        if (nvml.DeviceGetUtilizationRates) {
            nvmlUtilization_t util;
            if (nvml.DeviceGetUtilizationRates(device, &util) == NVML_SUCCESS) {
                gpu.utilization_percent = static_cast<float>(util.gpu);
            }
        }

        if (nvml.DeviceGetMemoryInfo) {
            nvmlMemory_t memInfo;
            if (nvml.DeviceGetMemoryInfo(device, &memInfo) == NVML_SUCCESS) {
                gpu.memory_used_mb = memInfo.used / (1024 * 1024);
                gpu.memory_total_mb = memInfo.total / (1024 * 1024);
            }
        }

        if (nvml.DeviceGetTemperature) {
            unsigned int temp;
            if (nvml.DeviceGetTemperature(device, NVML_TEMPERATURE_GPU, &temp) == NVML_SUCCESS) {
                gpu.temperature_celsius = temp;
            }
        }

        if (nvml.DeviceGetPowerUsage) {
            unsigned int powerMw;
            if (nvml.DeviceGetPowerUsage(device, &powerMw) == NVML_SUCCESS) {
                gpu.power_draw_watts = static_cast<float>(powerMw) / 1000.0f;
            }
        }

        if (nvml.DeviceGetEnforcedPowerLimit) {
            unsigned int limitMw;
            if (nvml.DeviceGetEnforcedPowerLimit(device, &limitMw) == NVML_SUCCESS) {
                gpu.power_limit_watts = static_cast<float>(limitMw) / 1000.0f;
            }
        }

        if (nvml.DeviceGetFanSpeed) {
            unsigned int fanSpeed;
            if (nvml.DeviceGetFanSpeed(device, &fanSpeed) == NVML_SUCCESS) {
                gpu.fan_speed_percent = fanSpeed;
            }
        }

        if (nvml.DeviceGetCurrPcieLinkGeneration) {
            unsigned int gen;
            if (nvml.DeviceGetCurrPcieLinkGeneration(device, &gen) == NVML_SUCCESS) {
                gpu.pcie_gen = gen;
            }
        }

        if (nvml.DeviceGetCurrPcieLinkWidth) {
            unsigned int width;
            if (nvml.DeviceGetCurrPcieLinkWidth(device, &width) == NVML_SUCCESS) {
                gpu.pcie_width = width;
            }
        }

        gpu.processes = collectGpuProcesses(i);
        gpus.push_back(std::move(gpu));
    }
#endif
    return gpus;
}

std::vector<GpuProcess> NvidiaCollector::collectGpuProcesses(unsigned int deviceIndex) {
    std::vector<GpuProcess> processes;
#ifdef _WIN32
    if (!m_available) return processes;

    nvmlDevice_t device;
    if (nvml.DeviceGetHandleByIndex(deviceIndex, &device) != NVML_SUCCESS) return processes;

    auto addProcesses = [&](auto fn) {
        if (!fn) return;
        unsigned int count = 64;
        std::vector<nvmlProcessInfo_t> infos(count);
        nvmlReturn_t result = fn(device, &count, infos.data());
        if (result == NVML_ERROR_INSUFFICIENT_SIZE) {
            infos.resize(count);
            result = fn(device, &count, infos.data());
        }
        if (result == NVML_SUCCESS) {
            for (unsigned int j = 0; j < count; ++j) {
                // Skip duplicates
                bool dup = false;
                for (const auto& p : processes) {
                    if (p.pid == infos[j].pid) { dup = true; break; }
                }
                if (dup) continue;

                GpuProcess proc;
                proc.pid = infos[j].pid;
                proc.name = getProcessName(proc.pid);
                if (infos[j].usedGpuMemory != ULLONG_MAX && infos[j].usedGpuMemory != 0) {
                    proc.gpu_memory_mb = infos[j].usedGpuMemory / (1024 * 1024);
                }
                processes.push_back(std::move(proc));
            }
        }
    };

    addProcesses(nvml.DeviceGetComputeRunningProcesses);
    addProcesses(nvml.DeviceGetGraphicsRunningProcesses);
#endif
    return processes;
}

std::string NvidiaCollector::getProcessName(uint32_t pid) {
#ifdef _WIN32
    HANDLE hProcess = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (hProcess) {
        char exePath[MAX_PATH];
        DWORD size = MAX_PATH;
        if (QueryFullProcessImageNameA(hProcess, 0, exePath, &size)) {
            CloseHandle(hProcess);
            std::string fullPath(exePath);
            auto pos = fullPath.find_last_of("\\/");
            return (pos != std::string::npos) ? fullPath.substr(pos + 1) : fullPath;
        }
        CloseHandle(hProcess);
    }
#endif
    return "pid:" + std::to_string(pid);
}

} // namespace gpuops
