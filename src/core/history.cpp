#include "core/history.h"
#include <nlohmann/json.hpp>
#include <fstream>

using json = nlohmann::json;

namespace gpuops {

HistoryBuffer::HistoryBuffer(size_t maxSize) : m_maxSize(maxSize) {}

void HistoryBuffer::push(const HistoryPoint& point) {
    m_points.push_back(point);
    while (m_points.size() > m_maxSize) {
        m_points.pop_front();
    }
}

void HistoryBuffer::pruneOlderThan(std::chrono::system_clock::time_point cutoff) {
    while (!m_points.empty() && m_points.front().time < cutoff) {
        m_points.pop_front();
    }
}

bool HistoryBuffer::saveToFile(const std::string& path) const {
    try {
        json arr = json::array();
        for (const auto& pt : m_points) {
            auto epoch = std::chrono::duration_cast<std::chrono::seconds>(
                pt.time.time_since_epoch()).count();
            json j;
            j["time"] = epoch;
            j["cpu"] = pt.cpu_util;
            j["mem"] = pt.memory_percent;
            j["gpu_util"] = pt.gpu_util;
            j["gpu_temp"] = pt.gpu_temp;
            j["gpu_mem"] = pt.gpu_mem_percent;
            arr.push_back(j);
        }
        std::ofstream f(path);
        if (!f) return false;
        f << arr.dump();
        return true;
    } catch (...) {
        return false;
    }
}

bool HistoryBuffer::loadFromFile(const std::string& path) {
    try {
        std::ifstream f(path);
        if (!f) return false;
        json arr = json::parse(f);
        m_points.clear();
        for (const auto& j : arr) {
            HistoryPoint pt;
            auto epoch = j.value("time", (int64_t)0);
            pt.time = std::chrono::system_clock::from_time_t(epoch);
            pt.cpu_util = j.value("cpu", 0.0);
            pt.memory_percent = j.value("mem", 0.0);
            pt.gpu_util = j.value("gpu_util", std::vector<double>{});
            pt.gpu_temp = j.value("gpu_temp", std::vector<double>{});
            pt.gpu_mem_percent = j.value("gpu_mem", std::vector<double>{});
            m_points.push_back(pt);
        }
        return true;
    } catch (...) {
        return false;
    }
}

} // namespace gpuops
