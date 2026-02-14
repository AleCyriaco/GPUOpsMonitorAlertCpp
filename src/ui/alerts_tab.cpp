#include "ui/alerts_tab.h"
#include "ui/mainwindow.h"
#include "ui/widgets.h"
#include "ui/theme.h"

#include <QPushButton>
#include <QFrame>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QUuid>
#include <chrono>
#include <ctime>

namespace gpuops {

AlertsTab::AlertsTab(MainWindow* mainWindow, QWidget* parent)
    : QWidget(parent), m_mainWindow(mainWindow) {
    buildUi();
}

void AlertsTab::buildUi() {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);

    auto* header = new QLabel("Alerts", this);
    header->setStyleSheet(QString("font-size: 20px; font-weight: bold; color: %1;")
                              .arg(theme::textPrimary().name()));
    layout->addWidget(header);

    m_subTabs = new QTabWidget(this);

    // Rules tab
    m_rulesScroll = new QScrollArea;
    m_rulesScroll->setWidgetResizable(true);
    m_rulesScroll->setFrameShape(QFrame::NoFrame);
    m_rulesContent = new QWidget;
    m_rulesLayout = new QVBoxLayout(m_rulesContent);
    m_rulesLayout->setContentsMargins(8, 8, 8, 8);
    m_rulesLayout->setSpacing(8);
    m_rulesScroll->setWidget(m_rulesContent);
    m_subTabs->addTab(m_rulesScroll, "Rules");

    // History tab
    m_historyScroll = new QScrollArea;
    m_historyScroll->setWidgetResizable(true);
    m_historyScroll->setFrameShape(QFrame::NoFrame);
    m_historyContent = new QWidget;
    m_historyLayout = new QVBoxLayout(m_historyContent);
    m_historyLayout->setContentsMargins(8, 8, 8, 8);
    m_historyLayout->setSpacing(4);
    m_historyScroll->setWidget(m_historyContent);
    m_subTabs->addTab(m_historyScroll, "History");

    layout->addWidget(m_subTabs);

    connect(m_subTabs, &QTabWidget::currentChanged, this, [this](int idx) {
        if (idx == 0) refreshRules();
        else refreshHistory();
    });

    refreshRules();
}

void AlertsTab::refreshRules() {
    QLayoutItem* item;
    while ((item = m_rulesLayout->takeAt(0))) {
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }

    // Add Rule button
    auto* addBtn = new QPushButton("+ Add Rule", m_rulesContent);
    addBtn->setStyleSheet(QString(
        "QPushButton { background: %1; color: white; border: none; border-radius: 4px; padding: 8px 16px; }"
        "QPushButton:hover { background: %2; }")
        .arg(theme::colorBlue().name(), theme::colorBlue().darker(120).name()));
    connect(addBtn, &QPushButton::clicked, this, &AlertsTab::onAddRule);
    m_rulesLayout->addWidget(addBtn, 0, Qt::AlignLeft);

    for (auto& rule : m_mainWindow->alertEngine().rules()) {
        auto* card = new QFrame(m_rulesContent);
        card->setFrameStyle(QFrame::StyledPanel);
        card->setStyleSheet(QString(
            "QFrame { background: %1; border: 1px solid %2; border-radius: 4px; padding: 8px; }")
            .arg(theme::bgCard().name(), theme::border().name()));

        auto* cardLayout = new QHBoxLayout(card);

        auto* enableCheck = new QCheckBox(card);
        enableCheck->setChecked(rule.enabled);
        std::string ruleId = rule.id;
        connect(enableCheck, &QCheckBox::toggled, this, [this, ruleId](bool checked) {
            m_mainWindow->alertEngine().toggleRule(ruleId, checked);
        });
        cardLayout->addWidget(enableCheck);

        auto* metricLabel = new QLabel(QString::fromStdString(alertMetricToString(rule.metric)), card);
        metricLabel->setStyleSheet(QString("font-weight: bold; color: %1;").arg(theme::textPrimary().name()));
        cardLayout->addWidget(metricLabel);

        auto* descLabel = new QLabel(
            QString("%1 %2%3%4")
                .arg(QString::fromStdString(comparisonOpToString(rule.op)))
                .arg(rule.threshold, 0, 'f', 0)
                .arg(QString::fromStdString(alertMetricUnit(rule.metric)))
                .arg(rule.duration_minutes > 0 ? QString(" for %1 min").arg(rule.duration_minutes) : ""),
            card);
        descLabel->setStyleSheet(QString("color: %1;").arg(theme::textMuted().name()));
        cardLayout->addWidget(descLabel);

        cardLayout->addStretch();

        auto* delBtn = new QPushButton("X", card);
        delBtn->setFixedSize(24, 24);
        delBtn->setStyleSheet(QString(
            "QPushButton { background: transparent; color: %1; border: none; font-weight: bold; }"
            "QPushButton:hover { color: white; background: %1; border-radius: 4px; }")
            .arg(theme::colorRed().name()));
        connect(delBtn, &QPushButton::clicked, this, [this, ruleId]() {
            m_mainWindow->alertEngine().removeRule(ruleId);
            refreshRules();
        });
        cardLayout->addWidget(delBtn);

        m_rulesLayout->addWidget(card);
    }

    m_rulesLayout->addStretch();
}

void AlertsTab::refreshHistory() {
    QLayoutItem* item;
    while ((item = m_historyLayout->takeAt(0))) {
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }

    auto* headerRow = new QHBoxLayout;
    auto* countLabel = new QLabel(
        QString("Alert History (%1)").arg(m_mainWindow->alertEngine().history().size()), m_historyContent);
    countLabel->setStyleSheet(QString("font-weight: bold; color: %1;").arg(theme::textPrimary().name()));
    headerRow->addWidget(countLabel);
    headerRow->addStretch();

    auto* clearBtn = new QPushButton("Clear", m_historyContent);
    connect(clearBtn, &QPushButton::clicked, this, [this]() {
        m_mainWindow->alertEngine().clearHistory();
        refreshHistory();
    });
    headerRow->addWidget(clearBtn);
    m_historyLayout->addLayout(headerRow);

    int shown = 0;
    for (const auto& entry : m_mainWindow->alertEngine().history()) {
        if (shown++ >= 100) break;

        auto* row = new QFrame(m_historyContent);
        row->setStyleSheet(QString(
            "QFrame { background: %1; border: 1px solid %2; border-radius: 4px; padding: 6px; }")
            .arg(theme::bgCard().name(), theme::border().name()));

        auto* rowLayout = new QHBoxLayout(row);
        rowLayout->setSpacing(8);

        int sev = (entry.severity == AlertSeverity::Info) ? 0 :
                  (entry.severity == AlertSeverity::Warning) ? 1 : 2;
        std::string sevStr = (sev == 0) ? "Info" : (sev == 1) ? "Warning" : "Critical";
        rowLayout->addWidget(new StatusBadge(QString::fromStdString(sevStr),
                                             theme::severityColor(sev), row));

        auto* msgLabel = new QLabel(QString::fromStdString(entry.message), row);
        msgLabel->setStyleSheet(QString("color: %1;").arg(theme::textPrimary().name()));
        rowLayout->addWidget(msgLabel, 1);

        auto time_t = std::chrono::system_clock::to_time_t(entry.fired_at);
        std::tm tm = {};
#ifdef _WIN32
        localtime_s(&tm, &time_t);
#else
        localtime_r(&time_t, &tm);
#endif
        char buf[32];
        std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tm);
        auto* timeLabel = new QLabel(buf, row);
        timeLabel->setStyleSheet(QString("color: %1; font-size: 10px;").arg(theme::textMuted().name()));
        rowLayout->addWidget(timeLabel);

        m_historyLayout->addWidget(row);
    }

    m_historyLayout->addStretch();
}

void AlertsTab::onAddRule() {
    QDialog dialog(this);
    dialog.setWindowTitle("Add Alert Rule");
    dialog.setMinimumWidth(350);

    auto* form = new QFormLayout(&dialog);

    auto* metricCombo = new QComboBox(&dialog);
    metricCombo->addItems({"GPU Temperature", "GPU Utilization", "GPU Memory %",
                           "GPU Power", "CPU Usage", "Memory Usage"});
    form->addRow("Metric:", metricCombo);

    auto* opCombo = new QComboBox(&dialog);
    opCombo->addItems({">", "<", "==", "!="});
    form->addRow("Operator:", opCombo);

    auto* thresholdSpin = new QDoubleSpinBox(&dialog);
    thresholdSpin->setRange(0, 10000);
    thresholdSpin->setValue(85);
    form->addRow("Threshold:", thresholdSpin);

    auto* durationSpin = new QSpinBox(&dialog);
    durationSpin->setRange(0, 60);
    durationSpin->setValue(0);
    durationSpin->setSuffix(" min (0 = immediate)");
    form->addRow("Duration:", durationSpin);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    form->addRow(buttons);

    if (dialog.exec() == QDialog::Accepted) {
        AlertRule rule;
        rule.id = QUuid::createUuid().toString().toStdString();
        rule.metric = static_cast<AlertMetric>(metricCombo->currentIndex());
        rule.op = static_cast<ComparisonOperator>(opCombo->currentIndex());
        rule.threshold = thresholdSpin->value();
        rule.duration_minutes = durationSpin->value();
        rule.enabled = true;

        m_mainWindow->alertEngine().addRule(rule);
        refreshRules();
    }
}

} // namespace gpuops
