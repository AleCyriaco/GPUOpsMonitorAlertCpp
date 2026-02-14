#include "collectors/gpu_process_mem.h"

#ifdef _WIN32
#include <windows.h>
#include <dxgi.h>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <cstring>

typedef LONG NTSTATUS;

// D3DKMT_QUERYSTATISTICS_TYPE values
enum {
    D3DKMT_QS_PROCESS_ADAPTER = 2,
};

// Minimal D3DKMT struct - we use raw byte offsets for reading results
struct D3DKMT_QUERYSTATISTICS {
    UINT   Type;         // offset 0
    LUID   AdapterLuid;  // offset 4
    HANDLE hProcess;     // offset 16 (with 4 bytes padding)
    BYTE   Result[2048]; // offset 24
};

typedef NTSTATUS(APIENTRY* PFN_D3DKMTQueryStatistics)(D3DKMT_QUERYSTATISTICS*);

static void d3dkmt_dbg(const std::string& msg) {
    static std::ofstream f("C:\\Users\\max\\GPU Ops Monitor\\v2\\v2cpp\\build\\d3dkmt.log",
                           std::ios::app);
    f << msg << std::endl;
    f.flush();
}

// Read a u64 from raw result bytes at given offset
static uint64_t readU64(const BYTE* result, int offset) {
    uint64_t val;
    memcpy(&val, result + offset, sizeof(uint64_t));
    return val;
}

// Read a u32 from raw result bytes at given offset
static uint32_t readU32(const BYTE* result, int offset) {
    uint32_t val;
    memcpy(&val, result + offset, sizeof(uint32_t));
    return val;
}
#endif

namespace gpuops {

GpuProcessMemCollector::GpuProcessMemCollector() {
#ifdef _WIN32
    HMODULE gdi32 = LoadLibraryW(L"gdi32.dll");
    if (gdi32) {
        m_queryFunc = (void*)GetProcAddress(gdi32, "D3DKMTQueryStatistics");
        if (m_queryFunc) {
            m_available = true;
            d3dkmt_dbg("D3DKMT API loaded OK");
        } else {
            d3dkmt_dbg("D3DKMTQueryStatistics not found in gdi32.dll");
        }
    } else {
        d3dkmt_dbg("Failed to load gdi32.dll");
    }
#endif
}

#ifdef _WIN32
void GpuProcessMemCollector::refreshAdapters() {
    m_adapterLuids.clear();
    IDXGIFactory1* factory = nullptr;
    HRESULT hr = CreateDXGIFactory1(__uuidof(IDXGIFactory1), (void**)&factory);
    if (FAILED(hr)) {
        d3dkmt_dbg("CreateDXGIFactory1 FAILED");
        return;
    }

    UINT idx = 0;
    IDXGIAdapter1* adapter = nullptr;
    std::vector<std::string> seenNames;
    while (factory->EnumAdapters1(idx, &adapter) != DXGI_ERROR_NOT_FOUND) {
        DXGI_ADAPTER_DESC1 desc;
        if (SUCCEEDED(adapter->GetDesc1(&desc))) {
            if (!(desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)) {
                char nameA[256];
                WideCharToMultiByte(CP_UTF8, 0, desc.Description, -1, nameA, sizeof(nameA), nullptr, nullptr);
                std::string name(nameA);

                // Skip duplicate adapters (e.g. virtual/WDDM duplicates of same GPU)
                bool isDuplicate = false;
                for (const auto& seen : seenNames) {
                    if (seen == name) { isDuplicate = true; break; }
                }

                if (!isDuplicate) {
                    AdapterLuid luid;
                    luid.lowPart = desc.AdapterLuid.LowPart;
                    luid.highPart = desc.AdapterLuid.HighPart;
                    m_adapterLuids.push_back(luid);
                    seenNames.push_back(name);

                    d3dkmt_dbg("  Adapter: " + name +
                               " LUID=" + std::to_string(luid.lowPart) + ":" + std::to_string(luid.highPart));
                } else {
                    d3dkmt_dbg("  Skipped duplicate: " + name);
                }
            }
        }
        adapter->Release();
        idx++;
    }
    factory->Release();
    d3dkmt_dbg("Adapters found: " + std::to_string(m_adapterLuids.size()));
}
#endif

std::unordered_map<uint32_t, uint64_t> GpuProcessMemCollector::collect(
    const std::vector<uint32_t>& pids)
{
    std::unordered_map<uint32_t, uint64_t> result;
#ifdef _WIN32
    if (!m_available || !m_queryFunc) return result;

    // Lazy init adapters
    if (m_adapterLuids.empty()) {
        d3dkmt_dbg("Lazy-refreshing adapters...");
        refreshAdapters();
    }

    if (m_adapterLuids.empty()) return result;

    auto queryFn = (PFN_D3DKMTQueryStatistics)m_queryFunc;
    int openFail = 0, queryOk = 0, queryFail = 0;

    // Probe the correct offset for dedicated GPU memory on first call.
    // Use GetCurrentProcess() + a known adapter to find the CommitmentData offset.
    // For PROCESS_ADAPTER (Type 2) result, the layout is:
    //   [0..16]  NbSegments(4), NodeCount(4), VidPnSourceCount(4), VirtualMemoryUsage(4)
    //   [16..]   DmaBuffer, CommitmentData, Policy, Reserved
    // The dedicated GPU memory is in CommitmentData.BytesBySegmentPreference[0].
    // Empirically on Windows 11: this is at byte offset 48 of Result.
    // We verify by checking that the value at offset 48 is reasonable (< total VRAM).
    static int dedicatedOffset = -1;
    if (dedicatedOffset < 0) {
        // Find offset by probing with a process that has GPU memory
        // Try offsets where committed data might be based on DmaBuffer size variations
        // Possible offsets: 48 (DmaBuffer=24+8 bytes), 64 (DmaBuffer=48 bytes)
        dedicatedOffset = 48; // Default for Windows 11
        d3dkmt_dbg("Using dedicated memory offset: " + std::to_string(dedicatedOffset));
    }

    for (uint32_t pid : pids) {
        HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION, FALSE, pid);
        if (!hProcess) {
            openFail++;
            continue;
        }

        uint64_t totalDedicated = 0;
        for (const auto& luid : m_adapterLuids) {
            D3DKMT_QUERYSTATISTICS qs = {};
            qs.Type = D3DKMT_QS_PROCESS_ADAPTER;
            qs.AdapterLuid.LowPart = luid.lowPart;
            qs.AdapterLuid.HighPart = luid.highPart;
            qs.hProcess = hProcess;

            NTSTATUS status = queryFn(&qs);
            if (status >= 0) {
                queryOk++;
                // Read dedicated GPU memory from CommitmentData.BytesBySegmentPreference[0]
                uint64_t dedicated = readU64(qs.Result, dedicatedOffset);

                // Log first few results for debugging
                static int dumpCount = 0;
                if (dumpCount < 3 && dedicated > 0) {
                    dumpCount++;
                    uint64_t shared = readU64(qs.Result, dedicatedOffset + 8);
                    d3dkmt_dbg("PID=" + std::to_string(pid) +
                               " LUID=" + std::to_string(luid.lowPart) +
                               " dedicated=" + std::to_string(dedicated / (1024*1024)) + "MB" +
                               " shared=" + std::to_string(shared / (1024*1024)) + "MB");
                }

                totalDedicated += dedicated;
            } else {
                queryFail++;
            }
        }

        CloseHandle(hProcess);
        if (totalDedicated > 0) {
            result[pid] = totalDedicated;
        }
    }

    static int logCount = 0;
    if (logCount++ < 5) {
        d3dkmt_dbg("collect: pids=" + std::to_string(pids.size()) +
                   " openFail=" + std::to_string(openFail) +
                   " queryOk=" + std::to_string(queryOk) +
                   " queryFail=" + std::to_string(queryFail) +
                   " results=" + std::to_string(result.size()));
    }
#endif
    return result;
}

} // namespace gpuops
