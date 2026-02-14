#include "collectors/process_collector.h"

#ifdef _WIN32
#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <algorithm>
#pragma comment(lib, "psapi.lib")
#endif

namespace gpuops {

ProcessCollector::ProcessCollector() {
#ifdef _WIN32
    MEMORYSTATUSEX memStatus = {};
    memStatus.dwLength = sizeof(memStatus);
    if (GlobalMemoryStatusEx(&memStatus)) {
        m_totalMemoryBytes = memStatus.ullTotalPhys;
    }
#endif
}

std::vector<ProcessInfo> ProcessCollector::collect(
    const std::unordered_map<uint32_t, std::pair<std::optional<uint64_t>, std::optional<uint32_t>>>& gpuMap)
{
    std::vector<ProcessInfo> processes;

#ifdef _WIN32
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return processes;

    PROCESSENTRY32W pe;
    pe.dwSize = sizeof(pe);

    if (Process32FirstW(snapshot, &pe)) {
        do {
            if (pe.th32ProcessID == 0) continue; // Skip System Idle

            ProcessInfo info;
            info.pid = pe.th32ProcessID;

            // Convert name from wide to UTF-8
            char nameA[260];
            WideCharToMultiByte(CP_UTF8, 0, pe.szExeFile, -1, nameA, sizeof(nameA), nullptr, nullptr);
            info.name = nameA;

            // Get full path and memory info
            HANDLE hProcess = OpenProcess(
                PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ, FALSE, pe.th32ProcessID);
            if (hProcess) {
                // Full command path
                char exePath[MAX_PATH];
                DWORD exeSize = MAX_PATH;
                if (QueryFullProcessImageNameA(hProcess, 0, exePath, &exeSize)) {
                    info.command = exePath;
                }

                // Memory
                PROCESS_MEMORY_COUNTERS_EX pmc = {};
                pmc.cb = sizeof(pmc);
                if (GetProcessMemoryInfo(hProcess, (PROCESS_MEMORY_COUNTERS*)&pmc, sizeof(pmc))) {
                    info.memory_mb = pmc.WorkingSetSize / (1024 * 1024);
                    if (m_totalMemoryBytes > 0) {
                        info.memory_percent = static_cast<float>(pmc.WorkingSetSize) /
                                              static_cast<float>(m_totalMemoryBytes) * 100.0f;
                    }
                }

                // User/owner
                HANDLE hToken = nullptr;
                if (OpenProcessToken(hProcess, TOKEN_QUERY, &hToken)) {
                    DWORD tokenInfoLen = 0;
                    GetTokenInformation(hToken, TokenUser, nullptr, 0, &tokenInfoLen);
                    if (tokenInfoLen > 0) {
                        std::vector<BYTE> tokenBuf(tokenInfoLen);
                        if (GetTokenInformation(hToken, TokenUser, tokenBuf.data(), tokenInfoLen, &tokenInfoLen)) {
                            TOKEN_USER* tokenUser = (TOKEN_USER*)tokenBuf.data();
                            char userName[256], domainName[256];
                            DWORD userLen = sizeof(userName), domainLen = sizeof(domainName);
                            SID_NAME_USE sidType;
                            if (LookupAccountSidA(nullptr, tokenUser->User.Sid, userName, &userLen,
                                                  domainName, &domainLen, &sidType)) {
                                info.user = userName;
                            }
                        }
                    }
                    CloseHandle(hToken);
                }

                CloseHandle(hProcess);
            }

            // Status - basic check
            info.status = "Running";

            // GPU info from map
            auto it = gpuMap.find(pe.th32ProcessID);
            if (it != gpuMap.end()) {
                info.gpu_memory_mb = it->second.first;
                info.gpu_id = it->second.second;
            }

            processes.push_back(std::move(info));

        } while (Process32NextW(snapshot, &pe));
    }

    CloseHandle(snapshot);

    // Sort by memory (descending) as CPU% requires two samples
    std::sort(processes.begin(), processes.end(),
              [](const ProcessInfo& a, const ProcessInfo& b) {
                  return a.memory_mb > b.memory_mb;
              });
#endif

    return processes;
}

} // namespace gpuops
