#pragma once
#include "models/types.h"
#include <deque>
#include <string>

namespace gpuops {

class HistoryBuffer {
public:
    HistoryBuffer(size_t maxSize = 43200); // 24h at 2s intervals

    void push(const HistoryPoint& point);
    void pruneOlderThan(std::chrono::system_clock::time_point cutoff);
    size_t size() const { return m_points.size(); }
    bool empty() const { return m_points.empty(); }
    const std::deque<HistoryPoint>& points() const { return m_points; }

    bool saveToFile(const std::string& path) const;
    bool loadFromFile(const std::string& path);

private:
    std::deque<HistoryPoint> m_points;
    size_t m_maxSize;
};

} // namespace gpuops
