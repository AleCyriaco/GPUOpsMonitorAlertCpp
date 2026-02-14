#pragma once
#include <QMainWindow>
#include <QTabWidget>
#include <QTimer>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QThread>
#include <memory>

#include "models/types.h"
#include "collectors/collector_state.h"
#include "core/alert_engine.h"
#include "core/history.h"
#include "core/settings.h"
#include "core/audit_log.h"

namespace gpuops {

class DashboardTab;
class GpusTab;
class ProcessesTab;
class AlertsTab;
class SettingsTab;

// Worker that runs collection in a separate thread
class CollectorWorker : public QObject {
    Q_OBJECT
public:
    CollectorWorker() {}

public slots:
    void doCollect();

signals:
    void snapshotReady(gpuops::MetricsSnapshot snapshot);
    void processesReady(std::vector<gpuops::ProcessInfo> processes);

private:
    CollectorState m_collector;
};

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

    SettingsManager& settingsManager() { return m_settingsMgr; }
    AlertEngine& alertEngine() { return m_alertEngine; }
    AuditLog& auditLog() { return m_auditLog; }
    HistoryBuffer& history() { return m_history; }
    const MetricsSnapshot& snapshot() const { return m_snapshot; }
    const std::vector<ProcessInfo>& processes() const { return m_processes; }

    void applySettings();

signals:
    void requestCollection();

private slots:
    void onSnapshotReady(gpuops::MetricsSnapshot snapshot);
    void onProcessesReady(std::vector<gpuops::ProcessInfo> processes);
    void onCollectTimer();
    void onAutoSaveTimer();
    void onTrayActivated(QSystemTrayIcon::ActivationReason reason);

private:
    void setupUi();
    void setupTray();
    void applyTheme();
    void updateHistory();

    QTabWidget* m_tabWidget = nullptr;
    DashboardTab* m_dashboardTab = nullptr;
    GpusTab* m_gpusTab = nullptr;
    ProcessesTab* m_processesTab = nullptr;
    AlertsTab* m_alertsTab = nullptr;
    SettingsTab* m_settingsTab = nullptr;

    QTimer* m_collectTimer = nullptr;
    QTimer* m_autoSaveTimer = nullptr;

    QSystemTrayIcon* m_trayIcon = nullptr;
    QMenu* m_trayMenu = nullptr;

    QThread* m_collectorThread = nullptr;
    CollectorWorker* m_collectorWorker = nullptr;

    MetricsSnapshot m_snapshot;
    std::vector<ProcessInfo> m_processes;

    SettingsManager m_settingsMgr;
    AlertEngine m_alertEngine;
    HistoryBuffer m_history;
    AuditLog m_auditLog;
};

} // namespace gpuops

Q_DECLARE_METATYPE(gpuops::MetricsSnapshot)
Q_DECLARE_METATYPE(std::vector<gpuops::ProcessInfo>)
