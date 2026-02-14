#include "ui/gpus_tab.h"
#include "ui/mainwindow.h"
#include "ui/widgets.h"
#include "ui/theme.h"

#include <QGridLayout>
#include <QPushButton>
#include <QFrame>
#include <QHeaderView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>
#include <QtCharts/QChart>

namespace gpuops {

GpusTab::GpusTab(MainWindow* mainWindow, QWidget* parent)
    : QWidget(parent), m_mainWindow(mainWindow) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    m_stack = new QStackedWidget(this);
    layout->addWidget(m_stack);

    buildListView();
    buildDetailView();
}

void GpusTab::buildListView() {
    m_listScroll = new QScrollArea;
    m_listScroll->setWidgetResizable(true);
    m_listScroll->setFrameShape(QFrame::NoFrame);

    m_listContent = new QWidget;
    m_listLayout = new QVBoxLayout(m_listContent);
    m_listLayout->setContentsMargins(16, 16, 16, 16);
    m_listLayout->setSpacing(theme::SECTION_SPACING);

    m_listHeader = new QLabel("GPUs");
    m_listHeader->setStyleSheet(QString("font-size: 20px; font-weight: bold; color: %1;")
                                    .arg(theme::textPrimary().name()));
    m_listLayout->addWidget(m_listHeader);

    m_gpuCardsLayout = new QVBoxLayout;
    m_gpuCardsLayout->setSpacing(8);
    m_listLayout->addLayout(m_gpuCardsLayout);

    m_listLayout->addStretch();
    m_listScroll->setWidget(m_listContent);
    m_stack->addWidget(m_listScroll);
}

void GpusTab::buildDetailView() {
    m_detailScroll = new QScrollArea;
    m_detailScroll->setWidgetResizable(true);
    m_detailScroll->setFrameShape(QFrame::NoFrame);

    m_detailContent = new QWidget;
    m_detailLayout = new QVBoxLayout(m_detailContent);
    m_detailLayout->setContentsMargins(16, 16, 16, 16);
    m_detailLayout->setSpacing(theme::SECTION_SPACING);

    m_detailScroll->setWidget(m_detailContent);
    m_stack->addWidget(m_detailScroll);
}

void GpusTab::refresh() {
    if (m_stack->currentIndex() == 0) {
        refreshList();
    } else {
        refreshDetail();
    }
}

void GpusTab::showDetail(uint32_t gpuId) {
    m_selectedGpuId = gpuId;
    m_stack->setCurrentIndex(1);
    refreshDetail();
}

void GpusTab::showList() {
    m_stack->setCurrentIndex(0);
    refreshList();
}

void GpusTab::refreshList() {
    // Clear old cards
    QLayoutItem* item;
    while ((item = m_gpuCardsLayout->takeAt(0))) {
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }

    const auto& gpus = m_mainWindow->snapshot().gpus;
    m_listHeader->setText(QString("GPUs - %1 detected").arg(gpus.size()));

    for (const auto& gpu : gpus) {
        auto* card = new QFrame(m_listContent);
        card->setFrameStyle(QFrame::StyledPanel);
        card->setCursor(Qt::PointingHandCursor);
        card->setStyleSheet(QString(
            "QFrame { background: %1; border: 1px solid %2; border-radius: %3px; padding: 12px; }"
            "QFrame:hover { border-color: %4; }")
            .arg(theme::bgCard().name(), theme::border().name())
            .arg(theme::CARD_ROUNDING)
            .arg(theme::colorBlue().name()));

        auto* cardLayout = new QVBoxLayout(card);
        cardLayout->setSpacing(8);

        // Header
        auto* headerRow = new QHBoxLayout;
        auto* nameLabel = new QLabel(QString::fromStdString(gpu.name), card);
        nameLabel->setStyleSheet(QString("font-weight: bold; font-size: 16px; color: %1;")
                                     .arg(theme::textPrimary().name()));
        headerRow->addWidget(nameLabel);
        headerRow->addWidget(new StatusBadge(QString::fromStdString(vendorToString(gpu.vendor)),
                                             theme::colorBlue(), card));
        headerRow->addStretch();
        cardLayout->addLayout(headerRow);

        // Metrics row
        auto* metricsGrid = new QGridLayout;
        metricsGrid->setSpacing(8);

        auto addMetric = [&](int r, int c, const QString& label, const QString& value, QColor color) {
            auto* w = new QWidget(card);
            auto* l = new QVBoxLayout(w);
            l->setContentsMargins(0, 0, 0, 0);
            l->setSpacing(1);
            auto* lbl = new QLabel(label, w);
            lbl->setStyleSheet(QString("color: %1; font-size: 10px;").arg(theme::textMuted().name()));
            l->addWidget(lbl);
            auto* val = new QLabel(value, w);
            val->setStyleSheet(QString("color: %1; font-size: 14px; font-weight: bold;").arg(color.name()));
            l->addWidget(val);
            metricsGrid->addWidget(w, r, c);
        };

        float util = gpu.utilization_percent.value_or(0);
        addMetric(0, 0, "Utilization", QString("%1%").arg(util, 0, 'f', 0), theme::utilizationColor(util));

        uint32_t temp = gpu.temperature_celsius.value_or(0);
        addMetric(0, 1, "Temperature", QString::fromUtf8("%1\u00B0C").arg(temp), theme::temperatureColor(temp));

        if (gpu.memory_used_mb && gpu.memory_total_mb) {
            addMetric(1, 0, "Memory",
                      QString("%1 / %2 MB").arg(*gpu.memory_used_mb).arg(*gpu.memory_total_mb),
                      theme::colorMemory());
        } else if (gpu.memory_total_mb) {
            addMetric(1, 0, "Memory", QString("%1 MB total").arg(*gpu.memory_total_mb), theme::colorMemory());
        } else {
            addMetric(1, 0, "Memory", "N/A", theme::textMuted());
        }

        if (gpu.power_draw_watts) {
            addMetric(1, 1, "Power", QString("%1 W").arg(*gpu.power_draw_watts, 0, 'f', 0), theme::colorOrange());
        } else {
            addMetric(1, 1, "Power", "N/A", theme::textMuted());
        }

        cardLayout->addLayout(metricsGrid);

        // Memory bar
        if (gpu.memory_used_mb && gpu.memory_total_mb && *gpu.memory_total_mb > 0) {
            auto* bar = new QProgressBar(card);
            bar->setTextVisible(false);
            bar->setFixedHeight(4);
            bar->setRange(0, 100);
            int pct = static_cast<int>((double)*gpu.memory_used_mb / *gpu.memory_total_mb * 100.0);
            bar->setValue(pct);
            bar->setStyleSheet(QString(
                "QProgressBar { background: %1; border: none; border-radius: 2px; }"
                "QProgressBar::chunk { background: %2; border-radius: 2px; }")
                .arg(theme::bgHover().name(), theme::colorMemory().name()));
            cardLayout->addWidget(bar);
        }

        // Click handler
        uint32_t gpuId = gpu.id;
        card->installEventFilter(this);
        card->setProperty("gpuId", gpuId);
        connect(card, &QObject::destroyed, []{}); // ensure event filter works
        // Use mouse press event via event filter
        card->setMouseTracking(true);

        // Simpler: use a button overlay
        auto* clickBtn = new QPushButton("View Details", card);
        clickBtn->setStyleSheet(QString(
            "QPushButton { background: transparent; border: 1px solid %1; border-radius: 4px; "
            "color: %2; padding: 4px 8px; font-size: 11px; }"
            "QPushButton:hover { background: %1; }")
            .arg(theme::border().name(), theme::colorBlue().name()));
        connect(clickBtn, &QPushButton::clicked, this, [this, gpuId]() { showDetail(gpuId); });
        cardLayout->addWidget(clickBtn, 0, Qt::AlignRight);

        m_gpuCardsLayout->addWidget(card);
    }
}

void GpusTab::refreshDetail() {
    // Clear old content
    QLayoutItem* item;
    while ((item = m_detailLayout->takeAt(0))) {
        if (item->widget()) item->widget()->deleteLater();
        if (item->layout()) {
            QLayoutItem* child;
            while ((child = item->layout()->takeAt(0))) {
                if (child->widget()) child->widget()->deleteLater();
                delete child;
            }
        }
        delete item;
    }

    const GpuMetrics* gpu = nullptr;
    for (const auto& g : m_mainWindow->snapshot().gpus) {
        if (g.id == m_selectedGpuId) { gpu = &g; break; }
    }
    if (!gpu) { showList(); return; }

    // Back button
    auto* backBtn = new QPushButton(QString::fromUtf8("\u2190 Back to GPUs"), m_detailContent);
    connect(backBtn, &QPushButton::clicked, this, &GpusTab::showList);
    m_detailLayout->addWidget(backBtn, 0, Qt::AlignLeft);

    // GPU name + info
    auto* nameLabel = new QLabel(QString::fromStdString(gpu->name), m_detailContent);
    nameLabel->setStyleSheet(QString("font-size: 20px; font-weight: bold; color: %1;")
                                 .arg(theme::textPrimary().name()));
    m_detailLayout->addWidget(nameLabel);

    auto* infoRow = new QHBoxLayout;
    infoRow->addWidget(new StatusBadge(QString::fromStdString(vendorToString(gpu->vendor)),
                                       theme::colorBlue(), m_detailContent));
    infoRow->addWidget(new QLabel(QString("Driver: %1").arg(QString::fromStdString(gpu->driver_version))));
    if (gpu->pcie_gen && gpu->pcie_width) {
        infoRow->addWidget(new QLabel(QString("PCIe Gen%1 x%2").arg(*gpu->pcie_gen).arg(*gpu->pcie_width)));
    }
    infoRow->addStretch();
    m_detailLayout->addLayout(infoRow);

    // Metric cards
    auto* metricsGrid = new QGridLayout;
    metricsGrid->setSpacing(12);

    auto* utilCard = new MetricCard("Utilization", m_detailContent);
    if (gpu->utilization_percent) {
        float u = *gpu->utilization_percent;
        utilCard->setValue(QString::number(u, 'f', 0), "%", "", theme::utilizationColor(u));
        utilCard->setProgress(u);
        utilCard->setColor(theme::utilizationColor(u));
    } else {
        utilCard->setValue("N/A");
    }
    metricsGrid->addWidget(utilCard, 0, 0);

    auto* tempCard = new MetricCard("Temperature", m_detailContent);
    if (gpu->temperature_celsius) {
        tempCard->setValue(QString::number(*gpu->temperature_celsius),
                           QString::fromUtf8("\u00B0C"), "", theme::temperatureColor(*gpu->temperature_celsius));
    } else {
        tempCard->setValue("N/A");
    }
    metricsGrid->addWidget(tempCard, 0, 1);

    auto* memCard = new MetricCard("Memory", m_detailContent);
    if (gpu->memory_used_mb && gpu->memory_total_mb && *gpu->memory_total_mb > 0) {
        double pct = (double)*gpu->memory_used_mb / *gpu->memory_total_mb * 100.0;
        memCard->setValue(QString("%1/%2 MB").arg(*gpu->memory_used_mb).arg(*gpu->memory_total_mb),
                          "", QString("%1%").arg(pct, 0, 'f', 0), theme::colorMemory());
        memCard->setProgress(pct);
        memCard->setColor(theme::colorMemory());
    } else {
        memCard->setValue("N/A");
    }
    metricsGrid->addWidget(memCard, 0, 2);

    auto* powerCard = new MetricCard("Power", m_detailContent);
    if (gpu->power_draw_watts) {
        QString sub;
        if (gpu->power_limit_watts) sub = QString("Limit: %1 W").arg(*gpu->power_limit_watts, 0, 'f', 0);
        powerCard->setValue(QString::number(*gpu->power_draw_watts, 'f', 0), "W", sub, theme::colorOrange());
    } else {
        powerCard->setValue("N/A");
    }
    metricsGrid->addWidget(powerCard, 0, 3);

    m_detailLayout->addLayout(metricsGrid);

    // GPU Processes table
    if (!gpu->processes.empty()) {
        auto* procLabel = new QLabel(QString("GPU Processes (%1)").arg(gpu->processes.size()), m_detailContent);
        procLabel->setStyleSheet(QString("font-size: 16px; font-weight: bold; color: %1;")
                                     .arg(theme::textPrimary().name()));
        m_detailLayout->addWidget(procLabel);

        auto* table = new QTableWidget(gpu->processes.size(), 3, m_detailContent);
        table->setHorizontalHeaderLabels({"PID", "Name", "GPU Memory"});
        table->horizontalHeader()->setStretchLastSection(true);
        table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
        table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
        table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Fixed);
        table->setColumnWidth(0, 70);
        table->setColumnWidth(2, 120);
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->setAlternatingRowColors(true);
        table->verticalHeader()->setVisible(false);

        for (int row = 0; row < (int)gpu->processes.size(); ++row) {
            const auto& proc = gpu->processes[row];

            auto* pidItem = new QTableWidgetItem(QString::number(proc.pid));
            pidItem->setFont(QFont("Consolas", 9));
            table->setItem(row, 0, pidItem);

            table->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(proc.name)));

            auto* memItem = new QTableWidgetItem;
            if (proc.gpu_memory_mb) {
                memItem->setText(QString("%1 MB").arg(*proc.gpu_memory_mb));
                memItem->setForeground(theme::colorPurple());
                memItem->setFont(QFont("Consolas", 9));
            } else {
                memItem->setText("N/A");
                memItem->setForeground(theme::textMuted());
            }
            table->setItem(row, 2, memItem);
        }

        m_detailLayout->addWidget(table);
    }

    m_detailLayout->addStretch();
}

} // namespace gpuops
