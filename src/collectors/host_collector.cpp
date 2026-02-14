#include "collectors/host_collector.h"

#ifdef _WIN32
#include <windows.h>
#include <pdh.h>
#include <iphlpapi.h>
#include <psapi.h>
#pragma comment(lib, "pdh.lib")
#pragma comment(lib, "iphlpapi.lib")

#include <vector>
#include <string>
#include <numeric>
#endif

namespace gpuops {

HostCollector::HostCollector() {
#ifdef _WIN32
    // Get hostname
    char hostname[256];
    DWORD size = sizeof(hostname);
    if (GetComputerNameA(hostname, &size)) {
        m_hostname = hostname;
    }

    // Get OS version
    OSVERSIONINFOEXW osvi = {};
    osvi.dwOSVersionInfoSize = sizeof(osvi);
    // Use RtlGetVersion for accurate version info
    typedef LONG(WINAPI* RtlGetVersionPtr)(OSVERSIONINFOEXW*);
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    if (ntdll) {
        auto rtlGetVersion = (RtlGetVersionPtr)GetProcAddress(ntdll, "RtlGetVersion");
        if (rtlGetVersion) {
            rtlGetVersion(&osvi);
            m_osName = "Windows " + std::to_string(osvi.dwMajorVersion) + "." +
                       std::to_string(osvi.dwMinorVersion) + " Build " +
                       std::to_string(osvi.dwBuildNumber);
        }
    }
    if (m_osName.empty()) m_osName = "Windows";

    // Init PDH for CPU usage
    PDH_HQUERY query;
    if (PdhOpenQueryW(nullptr, 0, &query) == ERROR_SUCCESS) {
        PDH_HCOUNTER counter;
        if (PdhAddEnglishCounterW(query, L"\\Processor(_Total)\\% Processor Time", 0, &counter) == ERROR_SUCCESS) {
            m_cpuQuery = query;
            m_cpuCounter = counter;
            PdhCollectQueryData((PDH_HQUERY)m_cpuQuery); // Prime first sample
        } else {
            PdhCloseQuery(query);
        }
    }
#endif
}

HostMetrics HostCollector::collect() {
    HostMetrics metrics;
    metrics.hostname = m_hostname;
    metrics.os = m_osName;

#ifdef _WIN32
    // CPU usage via PDH
    if (m_cpuQuery) {
        PdhCollectQueryData((PDH_HQUERY)m_cpuQuery);
        PDH_FMT_COUNTERVALUE value;
        if (PdhGetFormattedCounterValue((PDH_HCOUNTER)m_cpuCounter, PDH_FMT_DOUBLE, nullptr, &value) == ERROR_SUCCESS) {
            metrics.cpu_usage_percent = static_cast<float>(value.doubleValue);
        }
    }

    // CPU count
    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);
    metrics.cpu_count = static_cast<int>(sysInfo.dwNumberOfProcessors);

    // Memory
    MEMORYSTATUSEX memStatus = {};
    memStatus.dwLength = sizeof(memStatus);
    if (GlobalMemoryStatusEx(&memStatus)) {
        metrics.memory_total_mb = memStatus.ullTotalPhys / (1024 * 1024);
        metrics.memory_used_mb = (memStatus.ullTotalPhys - memStatus.ullAvailPhys) / (1024 * 1024);
    }

    // Disk - enumerate all fixed drives
    DWORD drives = GetLogicalDrives();
    double totalGb = 0.0, usedGb = 0.0;
    for (int i = 0; i < 26; ++i) {
        if (!(drives & (1 << i))) continue;
        char root[4] = { (char)('A' + i), ':', '\\', '\0' };
        UINT driveType = GetDriveTypeA(root);
        if (driveType != DRIVE_FIXED) continue;

        ULARGE_INTEGER freeBytesAvailable, totalBytes, totalFreeBytes;
        if (GetDiskFreeSpaceExA(root, &freeBytesAvailable, &totalBytes, &totalFreeBytes)) {
            double tGb = totalBytes.QuadPart / (1024.0 * 1024.0 * 1024.0);
            double fGb = totalFreeBytes.QuadPart / (1024.0 * 1024.0 * 1024.0);
            totalGb += tGb;
            usedGb += (tGb - fGb);
        }
    }
    metrics.disk_total_gb = totalGb;
    metrics.disk_used_gb = usedGb;

    // Network throughput
    ULONG bufSize = 0;
    GetAdaptersInfo(nullptr, &bufSize);
    if (bufSize > 0) {
        // Use GetIfTable for rx/tx bytes
        ULONG ifTableSize = 0;
        GetIfTable(nullptr, &ifTableSize, FALSE);
        if (ifTableSize > 0) {
            std::vector<BYTE> buf(ifTableSize);
            MIB_IFTABLE* ifTable = reinterpret_cast<MIB_IFTABLE*>(buf.data());
            if (GetIfTable(ifTable, &ifTableSize, FALSE) == NO_ERROR) {
                uint64_t totalRx = 0, totalTx = 0;
                for (DWORD j = 0; j < ifTable->dwNumEntries; ++j) {
                    MIB_IFROW& row = ifTable->table[j];
                    if (row.dwOperStatus == MIB_IF_OPER_STATUS_OPERATIONAL) {
                        totalRx += row.dwInOctets;
                        totalTx += row.dwOutOctets;
                    }
                }
                if (!m_firstCollection) {
                    metrics.network_rx_bytes_sec = (totalRx >= m_prevRx) ? (totalRx - m_prevRx) : 0;
                    metrics.network_tx_bytes_sec = (totalTx >= m_prevTx) ? (totalTx - m_prevTx) : 0;
                }
                m_prevRx = totalRx;
                m_prevTx = totalTx;
                m_firstCollection = false;
            }
        }
    }

    // Uptime
    metrics.uptime_seconds = GetTickCount64() / 1000;
#endif

    return metrics;
}

} // namespace gpuops
