#include "core/settings.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <filesystem>

using json = nlohmann::json;
namespace fs = std::filesystem;

namespace gpuops {

SettingsManager::SettingsManager() {
#ifdef _WIN32
    const char* appdata = std::getenv("APPDATA");
    if (appdata) {
        m_dataDir = std::string(appdata) + "\\GPUOpsMonitor\\v2";
    } else {
        m_dataDir = ".";
    }
#else
    const char* home = std::getenv("HOME");
    m_dataDir = home ? std::string(home) + "/.config/gpuops-monitor/v2" : ".";
#endif
    ensureDataDir();
}

void SettingsManager::ensureDataDir() {
    try {
        fs::create_directories(m_dataDir);
    } catch (...) {}
}

std::string SettingsManager::settingsPath() const {
    return m_dataDir + "/settings.json";
}

std::string SettingsManager::historyPath() const {
    return m_dataDir + "/metrics_history.json";
}

std::string SettingsManager::alertRulesPath() const {
    return m_dataDir + "/alert_rules.json";
}

bool SettingsManager::save() const {
    try {
        json j;
        j["dark_mode"] = m_settings.dark_mode;
        j["refresh_interval_secs"] = m_settings.refresh_interval_secs;
        j["process_limit"] = m_settings.process_limit;
        j["show_system_processes"] = m_settings.show_system_processes;
        j["webhook_url"] = m_settings.webhook_url;
        j["history_retention_hours"] = m_settings.history_retention_hours;
        j["gpu_disconnect_detection"] = m_settings.gpu_disconnect_detection;
        j["disconnect_threshold_ticks"] = m_settings.disconnect_threshold_ticks;

        std::ofstream f(settingsPath());
        if (!f) return false;
        f << j.dump(2);
        return true;
    } catch (...) {
        return false;
    }
}

bool SettingsManager::load() {
    try {
        std::ifstream f(settingsPath());
        if (!f) return false;
        json j = json::parse(f);

        m_settings.dark_mode = j.value("dark_mode", true);
        m_settings.refresh_interval_secs = j.value("refresh_interval_secs", 2);
        m_settings.process_limit = j.value("process_limit", 200);
        m_settings.show_system_processes = j.value("show_system_processes", false);
        m_settings.webhook_url = j.value("webhook_url", std::string());
        m_settings.history_retention_hours = j.value("history_retention_hours", 24);
        m_settings.gpu_disconnect_detection = j.value("gpu_disconnect_detection", true);
        m_settings.disconnect_threshold_ticks = j.value("disconnect_threshold_ticks", 3);
        return true;
    } catch (...) {
        return false;
    }
}

bool SettingsManager::exportTo(const std::string& path) const {
    try {
        json j;
        j["dark_mode"] = m_settings.dark_mode;
        j["refresh_interval_secs"] = m_settings.refresh_interval_secs;
        j["process_limit"] = m_settings.process_limit;
        j["show_system_processes"] = m_settings.show_system_processes;
        j["webhook_url"] = m_settings.webhook_url;
        j["history_retention_hours"] = m_settings.history_retention_hours;
        j["gpu_disconnect_detection"] = m_settings.gpu_disconnect_detection;
        j["disconnect_threshold_ticks"] = m_settings.disconnect_threshold_ticks;

        std::ofstream f(path);
        if (!f) return false;
        f << j.dump(2);
        return true;
    } catch (...) {
        return false;
    }
}

bool SettingsManager::importFrom(const std::string& path) {
    try {
        std::ifstream f(path);
        if (!f) return false;
        json j = json::parse(f);

        m_settings.dark_mode = j.value("dark_mode", m_settings.dark_mode);
        m_settings.refresh_interval_secs = j.value("refresh_interval_secs", m_settings.refresh_interval_secs);
        m_settings.process_limit = j.value("process_limit", m_settings.process_limit);
        m_settings.show_system_processes = j.value("show_system_processes", m_settings.show_system_processes);
        m_settings.webhook_url = j.value("webhook_url", m_settings.webhook_url);
        m_settings.history_retention_hours = j.value("history_retention_hours", m_settings.history_retention_hours);
        m_settings.gpu_disconnect_detection = j.value("gpu_disconnect_detection", m_settings.gpu_disconnect_detection);
        m_settings.disconnect_threshold_ticks = j.value("disconnect_threshold_ticks", m_settings.disconnect_threshold_ticks);
        return save();
    } catch (...) {
        return false;
    }
}

} // namespace gpuops
