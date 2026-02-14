#include "ui/mainwindow.h"
#include "ui/dashboard_tab.h"
#include "ui/gpus_tab.h"
#include "ui/processes_tab.h"
#include "ui/alerts_tab.h"
#include "ui/settings_tab.h"
#include "ui/theme.h"

#include <QApplication>
#include <QStatusBar>
#include <QLabel>
#include <chrono>

#ifdef _WIN32
#include <objbase.h>
#endif

namespace gpuops {

// ── CollectorWorker ──
void CollectorWorker::doCollect() {
#ifdef _WIN32
    // COM must be initialized per-thread for DXGI/D3DKMT
    static thread_local bool comInit = false;
    if (!comInit) {
        CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        comInit = true;
    }
#endif

    auto snapshot = m_collector.collectSnapshot();
    emit snapshotReady(snapshot);

    auto processes = m_collector.collectProcesses();
    emit processesReady(processes);
}

// ── MainWindow ──
MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    qRegisterMetaType<gpuops::MetricsSnapshot>("gpuops::MetricsSnapshot");
    qRegisterMetaType<std::vector<gpuops::ProcessInfo>>("std::vector<gpuops::ProcessInfo>");

    // Load settings & history
    m_settingsMgr.load();
    m_history.loadFromFile(m_settingsMgr.historyPath());

    setupUi();
    setupTray();
    applyTheme();

    // Collector in background thread
    m_collectorThread = new QThread(this);
    m_collectorWorker = new CollectorWorker();
    m_collectorWorker->moveToThread(m_collectorThread);

    connect(this, &MainWindow::requestCollection, m_collectorWorker, &CollectorWorker::doCollect);
    connect(m_collectorWorker, &CollectorWorker::snapshotReady, this, &MainWindow::onSnapshotReady);
    connect(m_collectorWorker, &CollectorWorker::processesReady, this, &MainWindow::onProcessesReady);

    m_collectorThread->start();

    // Collection timer
    m_collectTimer = new QTimer(this);
    connect(m_collectTimer, &QTimer::timeout, this, &MainWindow::onCollectTimer);
    m_collectTimer->start(m_settingsMgr.settings().refresh_interval_secs * 1000);

    // Auto-save history every 5 minutes
    m_autoSaveTimer = new QTimer(this);
    connect(m_autoSaveTimer, &QTimer::timeout, this, &MainWindow::onAutoSaveTimer);
    m_autoSaveTimer->start(5 * 60 * 1000);

    // Trigger first collection immediately
    emit requestCollection();
}

MainWindow::~MainWindow() {
    m_collectorThread->quit();
    m_collectorThread->wait();
    delete m_collectorWorker;

    // Save state
    m_history.saveToFile(m_settingsMgr.historyPath());
    m_settingsMgr.save();
}

void MainWindow::setupUi() {
    setWindowTitle("GPU Ops Monitor v2");
    resize(1200, 800);
    setMinimumSize(900, 600);

    m_tabWidget = new QTabWidget(this);
    m_tabWidget->setTabPosition(QTabWidget::North);

    m_dashboardTab = new DashboardTab(this);
    m_gpusTab = new GpusTab(this);
    m_processesTab = new ProcessesTab(this);
    m_alertsTab = new AlertsTab(this);
    m_settingsTab = new SettingsTab(this);

    m_tabWidget->addTab(m_dashboardTab, "Dashboard");
    m_tabWidget->addTab(m_gpusTab, "GPUs");
    m_tabWidget->addTab(m_processesTab, "Processes");
    m_tabWidget->addTab(m_alertsTab, "Alerts");
    m_tabWidget->addTab(m_settingsTab, "Settings");

    setCentralWidget(m_tabWidget);

    statusBar()->showMessage("Waiting for metrics...");
}

void MainWindow::setupTray() {
    m_trayIcon = new QSystemTrayIcon(this);
    m_trayIcon->setToolTip("GPU Ops Monitor v2");

    m_trayMenu = new QMenu(this);
    m_trayMenu->addAction("Show Window", this, [this]() {
        show();
        raise();
        activateWindow();
    });
    m_trayMenu->addSeparator();
    m_trayMenu->addAction("Quit", qApp, &QApplication::quit);

    m_trayIcon->setContextMenu(m_trayMenu);
    m_trayIcon->show();

    connect(m_trayIcon, &QSystemTrayIcon::activated, this, &MainWindow::onTrayActivated);
}

void MainWindow::applyTheme() {
    if (m_settingsMgr.settings().dark_mode) {
        qApp->setStyleSheet(QString(
            "QWidget { background-color: %1; color: %2; font-family: 'Segoe UI', sans-serif; }"
            "QTabWidget::pane { border: 1px solid %3; }"
            "QTabBar::tab { background: %4; color: %5; padding: 8px 16px; border: 1px solid %3; "
            "    border-bottom: none; border-top-left-radius: 4px; border-top-right-radius: 4px; }"
            "QTabBar::tab:selected { background: %1; color: white; }"
            "QTabBar::tab:hover { background: %6; }"
            "QScrollBar:vertical { background: %4; width: 8px; border: none; }"
            "QScrollBar::handle:vertical { background: %3; border-radius: 4px; min-height: 20px; }"
            "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }"
            "QTableWidget { gridline-color: %3; background: %4; alternate-background-color: %1; }"
            "QTableWidget::item { padding: 4px; }"
            "QHeaderView::section { background: %4; color: %5; border: 1px solid %3; padding: 4px; }"
            "QLineEdit { background: %4; border: 1px solid %3; border-radius: 4px; padding: 6px; color: %2; }"
            "QPushButton { background: %6; color: %2; border: 1px solid %3; border-radius: 4px; padding: 6px 12px; }"
            "QPushButton:hover { background: %3; }"
            "QComboBox { background: %4; border: 1px solid %3; border-radius: 4px; padding: 4px; color: %2; }"
            "QCheckBox { color: %2; }"
            "QGroupBox { border: 1px solid %3; border-radius: 4px; margin-top: 8px; padding-top: 16px; color: %2; }"
            "QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; padding: 0 4px; }"
            "QStatusBar { background: %4; color: %5; border-top: 1px solid %3; }"
        )
            .arg(theme::bgPrimary().name())   // %1
            .arg(theme::textPrimary().name()) // %2
            .arg(theme::border().name())      // %3
            .arg(theme::bgSecondary().name()) // %4
            .arg(theme::textMuted().name())   // %5
            .arg(theme::bgHover().name())     // %6
        );
    } else {
        qApp->setStyleSheet("");
    }
}

void MainWindow::applySettings() {
    m_collectTimer->setInterval(m_settingsMgr.settings().refresh_interval_secs * 1000);
    applyTheme();
    m_settingsMgr.save();
}

void MainWindow::onCollectTimer() {
    emit requestCollection();
}

void MainWindow::onSnapshotReady(gpuops::MetricsSnapshot snapshot) {
    m_snapshot = std::move(snapshot);
    updateHistory();

    // Evaluate alerts
    m_alertEngine.evaluate(m_snapshot);

    // Update all tabs
    m_dashboardTab->refresh();
    m_gpusTab->refresh();

    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    std::tm tm = {};
#ifdef _WIN32
    localtime_s(&tm, &time_t);
#else
    localtime_r(&time_t, &tm);
#endif
    char buf[32];
    std::strftime(buf, sizeof(buf), "%H:%M:%S", &tm);
    statusBar()->showMessage(
        QString("Live | %1 GPU(s) | Updated %2 | History: %3 pts")
            .arg(m_snapshot.gpus.size())
            .arg(buf)
            .arg(m_history.size()));
}

void MainWindow::onProcessesReady(std::vector<gpuops::ProcessInfo> processes) {
    m_processes = std::move(processes);
    m_processesTab->refresh();
}

void MainWindow::updateHistory() {
    HistoryPoint pt;
    pt.time = m_snapshot.collected_at;
    pt.cpu_util = m_snapshot.host.cpu_usage_percent;
    if (m_snapshot.host.memory_total_mb > 0) {
        pt.memory_percent = (double)m_snapshot.host.memory_used_mb /
                            (double)m_snapshot.host.memory_total_mb * 100.0;
    }
    for (const auto& gpu : m_snapshot.gpus) {
        pt.gpu_util.push_back(gpu.utilization_percent.value_or(0.0));
        pt.gpu_temp.push_back(gpu.temperature_celsius.value_or(0));
        if (gpu.memory_used_mb && gpu.memory_total_mb && *gpu.memory_total_mb > 0) {
            pt.gpu_mem_percent.push_back((double)*gpu.memory_used_mb / (double)*gpu.memory_total_mb * 100.0);
        } else {
            pt.gpu_mem_percent.push_back(0.0);
        }
    }
    m_history.push(pt);
}

void MainWindow::onAutoSaveTimer() {
    auto cutoff = std::chrono::system_clock::now() -
                  std::chrono::hours(m_settingsMgr.settings().history_retention_hours);
    m_history.pruneOlderThan(cutoff);
    m_history.saveToFile(m_settingsMgr.historyPath());
}

void MainWindow::onTrayActivated(QSystemTrayIcon::ActivationReason reason) {
    if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick) {
        show();
        raise();
        activateWindow();
    }
}

} // namespace gpuops
