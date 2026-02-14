#pragma once
#include "models/types.h"
#include <string>

namespace gpuops {

class SettingsManager {
public:
    SettingsManager();

    AppSettings& settings() { return m_settings; }
    const AppSettings& settings() const { return m_settings; }

    bool save() const;
    bool load();
    bool exportTo(const std::string& path) const;
    bool importFrom(const std::string& path);

    std::string dataDir() const { return m_dataDir; }
    std::string settingsPath() const;
    std::string historyPath() const;
    std::string alertRulesPath() const;

private:
    AppSettings m_settings;
    std::string m_dataDir;
    void ensureDataDir();
};

} // namespace gpuops
