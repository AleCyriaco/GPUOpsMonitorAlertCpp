#include "ui/settings_tab.h"
#include "ui/mainwindow.h"
#include "ui/theme.h"

#include <QGroupBox>
#include <QCheckBox>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QFormLayout>
#include <QFileDialog>
#include <QScrollArea>
#include <QFrame>

namespace gpuops {

SettingsTab::SettingsTab(MainWindow* mainWindow, QWidget* parent)
    : QWidget(parent), m_mainWindow(mainWindow) {
    buildUi();
}

void SettingsTab::buildUi() {
    auto* outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(0, 0, 0, 0);

    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);

    auto* content = new QWidget;
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(16);

    auto* header = new QLabel("Settings", content);
    header->setStyleSheet(QString("font-size: 20px; font-weight: bold; color: %1;")
                              .arg(theme::textPrimary().name()));
    layout->addWidget(header);

    auto& settings = m_mainWindow->settingsManager().settings();

    // ── Appearance ──
    auto* appearGroup = new QGroupBox("Appearance", content);
    auto* appearLayout = new QFormLayout(appearGroup);

    auto* darkModeCheck = new QCheckBox("Dark Mode", appearGroup);
    darkModeCheck->setChecked(settings.dark_mode);
    connect(darkModeCheck, &QCheckBox::toggled, this, [this](bool checked) {
        m_mainWindow->settingsManager().settings().dark_mode = checked;
        m_mainWindow->applySettings();
    });
    appearLayout->addRow(darkModeCheck);
    layout->addWidget(appearGroup);

    // ── Data Collection ──
    auto* collectionGroup = new QGroupBox("Data Collection", content);
    auto* collectionLayout = new QFormLayout(collectionGroup);

    auto* intervalCombo = new QComboBox(collectionGroup);
    intervalCombo->addItems({"1 second", "2 seconds", "5 seconds", "10 seconds"});
    int intervals[] = {1, 2, 5, 10};
    for (int i = 0; i < 4; i++) {
        if (intervals[i] == settings.refresh_interval_secs) {
            intervalCombo->setCurrentIndex(i);
            break;
        }
    }
    connect(intervalCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this, intervals](int idx) {
                m_mainWindow->settingsManager().settings().refresh_interval_secs = intervals[idx];
                m_mainWindow->applySettings();
            });
    collectionLayout->addRow("Refresh Interval:", intervalCombo);

    auto* limitCombo = new QComboBox(collectionGroup);
    limitCombo->addItems({"50", "100", "200", "500"});
    int limits[] = {50, 100, 200, 500};
    for (int i = 0; i < 4; i++) {
        if (limits[i] == settings.process_limit) {
            limitCombo->setCurrentIndex(i);
            break;
        }
    }
    connect(limitCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this, limits](int idx) {
                m_mainWindow->settingsManager().settings().process_limit = limits[idx];
                m_mainWindow->applySettings();
            });
    collectionLayout->addRow("Process Limit:", limitCombo);

    auto* showSysCheck = new QCheckBox("Show System Processes", collectionGroup);
    showSysCheck->setChecked(settings.show_system_processes);
    connect(showSysCheck, &QCheckBox::toggled, this, [this](bool checked) {
        m_mainWindow->settingsManager().settings().show_system_processes = checked;
        m_mainWindow->applySettings();
    });
    collectionLayout->addRow(showSysCheck);
    layout->addWidget(collectionGroup);

    // ── GPU Monitoring ──
    auto* gpuGroup = new QGroupBox("GPU Monitoring", content);
    auto* gpuLayout = new QFormLayout(gpuGroup);

    auto* disconnectCheck = new QCheckBox("Enable GPU Disconnect Detection", gpuGroup);
    disconnectCheck->setChecked(settings.gpu_disconnect_detection);
    connect(disconnectCheck, &QCheckBox::toggled, this, [this](bool checked) {
        m_mainWindow->settingsManager().settings().gpu_disconnect_detection = checked;
        m_mainWindow->applySettings();
    });
    gpuLayout->addRow(disconnectCheck);

    auto* retentionCombo = new QComboBox(gpuGroup);
    retentionCombo->addItems({"6 hours", "12 hours", "24 hours", "48 hours"});
    int retentions[] = {6, 12, 24, 48};
    for (int i = 0; i < 4; i++) {
        if (retentions[i] == settings.history_retention_hours) {
            retentionCombo->setCurrentIndex(i);
            break;
        }
    }
    connect(retentionCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this, retentions](int idx) {
                m_mainWindow->settingsManager().settings().history_retention_hours = retentions[idx];
                m_mainWindow->applySettings();
            });
    gpuLayout->addRow("History Retention:", retentionCombo);
    layout->addWidget(gpuGroup);

    // ── Notifications ──
    auto* notifGroup = new QGroupBox("Notifications", content);
    auto* notifLayout = new QFormLayout(notifGroup);

    auto* webhookEdit = new QLineEdit(QString::fromStdString(settings.webhook_url), notifGroup);
    webhookEdit->setPlaceholderText("https://hooks.example.com/webhook");
    connect(webhookEdit, &QLineEdit::editingFinished, this, [this, webhookEdit]() {
        m_mainWindow->settingsManager().settings().webhook_url = webhookEdit->text().toStdString();
        m_mainWindow->applySettings();
    });
    notifLayout->addRow("Webhook URL:", webhookEdit);
    layout->addWidget(notifGroup);

    // ── Configuration ──
    auto* configGroup = new QGroupBox("Configuration", content);
    auto* configLayout = new QHBoxLayout(configGroup);

    auto* exportBtn = new QPushButton("Export Settings", configGroup);
    connect(exportBtn, &QPushButton::clicked, this, [this]() {
        auto path = QFileDialog::getSaveFileName(this, "Export Settings", "settings.json", "JSON (*.json)");
        if (!path.isEmpty()) {
            m_mainWindow->settingsManager().exportTo(path.toStdString());
            m_mainWindow->auditLog().log("export", "settings", "success", path.toStdString());
        }
    });
    configLayout->addWidget(exportBtn);

    auto* importBtn = new QPushButton("Import Settings", configGroup);
    connect(importBtn, &QPushButton::clicked, this, [this]() {
        auto path = QFileDialog::getOpenFileName(this, "Import Settings", "", "JSON (*.json)");
        if (!path.isEmpty()) {
            m_mainWindow->settingsManager().importFrom(path.toStdString());
            m_mainWindow->applySettings();
            m_mainWindow->auditLog().log("import", "settings", "success", path.toStdString());
        }
    });
    configLayout->addWidget(importBtn);
    configLayout->addStretch();
    layout->addWidget(configGroup);

    // ── About ──
    auto* aboutGroup = new QGroupBox("About", content);
    auto* aboutLayout = new QVBoxLayout(aboutGroup);
    aboutLayout->addWidget(new QLabel("GPU Ops Monitor v2.0.0", aboutGroup));
    aboutLayout->addWidget(new QLabel("C++ / Qt6 Desktop Application", aboutGroup));
    aboutLayout->addWidget(new QLabel("License: MIT", aboutGroup));
    layout->addWidget(aboutGroup);

    layout->addStretch();
    scroll->setWidget(content);
    outerLayout->addWidget(scroll);
}

} // namespace gpuops
