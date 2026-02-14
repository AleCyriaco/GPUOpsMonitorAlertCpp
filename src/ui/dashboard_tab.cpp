#include "ui/dashboard_tab.h"
#include "ui/mainwindow.h"
#include "ui/widgets.h"
#include "ui/theme.h"

#include <QGridLayout>
#include <QFrame>
#include <QProgressBar>
#include <QtCharts/QValueAxis>

namespace gpuops {

DashboardTab::DashboardTab(MainWindow* mainWindow, QWidget* parent)
    : QScrollArea(parent), m_mainWindow(mainWindow) {
    setWidgetResizable(true);
    setFrameShape(QFrame::NoFrame);
    buildUi();
}

void DashboardTab::buildUi() {
    m_content = new QWidget(this);
    m_layout = new QVBoxLayout(m_content);
    m_layout->setContentsMargins(16, 16, 16, 16);
    m_layout->setSpacing(theme::SECTION_SPACING);

    // Header
    m_headerLabel = new QLabel("Dashboard", m_content);
    m_headerLabel->setStyleSheet(QString("font-size: 20px; font-weight: bold; color: %1;")
                                     .arg(theme::textPrimary().name()));
    m_layout->addWidget(m_headerLabel);

    // Host metric cards row
    auto* hostGrid = new QGridLayout;
    hostGrid->setSpacing(12);

    m_cpuCard = new MetricCard("CPU", m_content);
    m_memCard = new MetricCard("Memory", m_content);
    m_diskCard = new MetricCard("Disk", m_content);
    m_netCard = new MetricCard("Network", m_content);

    hostGrid->addWidget(m_cpuCard, 0, 0);
    hostGrid->addWidget(m_memCard, 0, 1);
    hostGrid->addWidget(m_diskCard, 0, 2);
    hostGrid->addWidget(m_netCard, 0, 3);
    m_layout->addLayout(hostGrid);

    // GPU rows
    m_gpuRowsWidget = new QWidget(m_content);
    m_gpuRowsLayout = new QVBoxLayout(m_gpuRowsWidget);
    m_gpuRowsLayout->setContentsMargins(0, 0, 0, 0);
    m_gpuRowsLayout->setSpacing(8);
    m_layout->addWidget(m_gpuRowsWidget);

    // Charts (2x2)
    auto* chartsGrid = new QGridLayout;
    chartsGrid->setSpacing(12);

    auto makeChart = [this](const QString& title) -> QChartView* {
        auto* chart = new QChart();
        chart->setTitle(title);
        chart->setTitleBrush(QBrush(theme::textPrimary()));
        chart->setBackgroundBrush(QBrush(theme::bgCard()));
        chart->legend()->setLabelColor(theme::textMuted());
        chart->setMargins(QMargins(4, 4, 4, 4));

        auto* axisY = new QValueAxis;
        axisY->setRange(0, 100);
        axisY->setLabelsColor(theme::textMuted());
        axisY->setGridLineColor(theme::border());
        chart->addAxis(axisY, Qt::AlignLeft);

        auto* view = new QChartView(chart, m_content);
        view->setRenderHint(QPainter::Antialiasing);
        view->setFixedHeight(theme::CHART_HEIGHT);
        return view;
    };

    m_cpuMemChart = makeChart("CPU & Memory");
    m_gpuUtilChart = makeChart("GPU Utilization");
    m_gpuMemChart = makeChart("GPU VRAM");
    m_gpuTempChart = makeChart("GPU Temperature");

    // Set temperature range
    if (auto* ax = dynamic_cast<QValueAxis*>(m_gpuTempChart->chart()->axes(Qt::Vertical).value(0))) {
        ax->setRange(0, 120);
    }

    chartsGrid->addWidget(m_cpuMemChart, 0, 0);
    chartsGrid->addWidget(m_gpuUtilChart, 0, 1);
    chartsGrid->addWidget(m_gpuMemChart, 1, 0);
    chartsGrid->addWidget(m_gpuTempChart, 1, 1);
    m_layout->addLayout(chartsGrid);

    // Uptime
    m_uptimeLabel = new QLabel("", m_content);
    m_uptimeLabel->setStyleSheet(QString("color: %1; font-size: 11px;").arg(theme::textMuted().name()));
    m_layout->addWidget(m_uptimeLabel);

    m_layout->addStretch();
    setWidget(m_content);
}

void DashboardTab::refresh() {
    updateHostCards();
    updateGpuRows();
    updateCharts();
}

void DashboardTab::updateHostCards() {
    const auto& host = m_mainWindow->snapshot().host;

    // CPU
    m_cpuCard->setValue(QString::number(host.cpu_usage_percent, 'f', 0), "%",
                        QString("%1 cores").arg(host.cpu_count),
                        theme::utilizationColor(host.cpu_usage_percent));
    m_cpuCard->setProgress(host.cpu_usage_percent);
    m_cpuCard->setColor(theme::colorCpu());

    // Memory
    double memPct = host.memory_total_mb > 0
        ? (double)host.memory_used_mb / host.memory_total_mb * 100.0 : 0;
    double usedGb = host.memory_used_mb / 1024.0;
    double totalGb = host.memory_total_mb / 1024.0;
    m_memCard->setValue(QString::number(usedGb, 'f', 1), "GB",
                        QString("%1 / %2 GB (%3%)")
                            .arg(usedGb, 0, 'f', 1).arg(totalGb, 0, 'f', 1).arg((int)memPct),
                        theme::colorMemory());
    m_memCard->setProgress(memPct);
    m_memCard->setColor(theme::colorMemory());

    // Disk
    double diskPct = host.disk_total_gb > 0 ? host.disk_used_gb / host.disk_total_gb * 100.0 : 0;
    m_diskCard->setValue(QString::number(host.disk_used_gb, 'f', 0), "GB",
                         QString("%1 / %2 GB").arg(host.disk_used_gb, 0, 'f', 0).arg(host.disk_total_gb, 0, 'f', 0),
                         theme::colorDisk());
    m_diskCard->setProgress(diskPct);
    m_diskCard->setColor(theme::colorDisk());

    // Network
    m_netCard->setValue(
        QString::fromUtf8("\u2193 ") + formatBytesPerSec(host.network_rx_bytes_sec), "",
        QString::fromUtf8("\u2191 ") + formatBytesPerSec(host.network_tx_bytes_sec),
        theme::colorNetwork());
    m_netCard->setProgress(-1);

    // Header
    m_headerLabel->setText(QString("Dashboard - %1 (%2)")
                               .arg(QString::fromStdString(host.hostname),
                                    QString::fromStdString(host.os)));

    // Uptime
    m_uptimeLabel->setText("Uptime: " + formatUptime(host.uptime_seconds));
}

void DashboardTab::updateGpuRows() {
    // Clear old rows
    QLayoutItem* item;
    while ((item = m_gpuRowsLayout->takeAt(0))) {
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }

    for (const auto& gpu : m_mainWindow->snapshot().gpus) {
        auto* row = new QFrame(m_gpuRowsWidget);
        row->setFrameStyle(QFrame::StyledPanel);
        row->setStyleSheet(QString(
            "QFrame { background: %1; border: 1px solid %2; border-radius: %3px; padding: 8px; }")
            .arg(theme::bgCard().name(), theme::border().name())
            .arg(theme::CARD_ROUNDING));

        auto* rowLayout = new QVBoxLayout(row);
        rowLayout->setSpacing(6);

        // Row 1: name + vendor + power
        auto* topRow = new QHBoxLayout;
        auto* nameLabel = new QLabel(QString::fromStdString(gpu.name), row);
        nameLabel->setStyleSheet(QString("font-weight: bold; font-size: 14px; color: %1;")
                                     .arg(theme::textPrimary().name()));
        topRow->addWidget(nameLabel);

        topRow->addWidget(new StatusBadge(QString::fromStdString(vendorToString(gpu.vendor)),
                                          theme::colorBlue(), row));

        auto* liveLabel = new QLabel(QString::fromUtf8("\u25CF Live"), row);
        liveLabel->setStyleSheet(QString("color: %1; font-size: 11px;").arg(theme::colorGreen().name()));
        topRow->addWidget(liveLabel);

        topRow->addStretch();

        if (gpu.power_draw_watts) {
            auto* powerLabel = new QLabel(QString("%1 W").arg(*gpu.power_draw_watts, 0, 'f', 0), row);
            powerLabel->setStyleSheet(QString("color: %1;").arg(theme::colorOrange().name()));
            topRow->addWidget(powerLabel);
        }
        rowLayout->addLayout(topRow);

        // Row 2: 3 metrics with bars
        auto* metricsRow = new QHBoxLayout;
        metricsRow->setSpacing(16);

        auto addMetricBar = [&](const QString& label, const QString& value, double pct, QColor color) {
            auto* metricWidget = new QWidget(row);
            auto* ml = new QVBoxLayout(metricWidget);
            ml->setContentsMargins(0, 0, 0, 0);
            ml->setSpacing(2);

            auto* titleLabel = new QLabel(label, metricWidget);
            titleLabel->setStyleSheet(QString("color: %1; font-size: 10px;").arg(theme::textMuted().name()));
            ml->addWidget(titleLabel);

            auto* valLabel = new QLabel(value, metricWidget);
            valLabel->setStyleSheet(QString("color: %1; font-size: 16px; font-weight: bold;").arg(color.name()));
            ml->addWidget(valLabel);

            auto* bar = new QProgressBar(metricWidget);
            bar->setTextVisible(false);
            bar->setFixedHeight(4);
            bar->setRange(0, 100);
            bar->setValue(static_cast<int>(pct));
            bar->setStyleSheet(QString(
                "QProgressBar { background: %1; border: none; border-radius: 2px; }"
                "QProgressBar::chunk { background: %2; border-radius: 2px; }")
                .arg(theme::bgHover().name(), color.name()));
            ml->addWidget(bar);

            metricsRow->addWidget(metricWidget);
        };

        // Utilization
        float util = gpu.utilization_percent.value_or(0);
        addMetricBar("Utilization", QString("%1%").arg(util, 0, 'f', 0),
                     util, theme::utilizationColor(util));

        // VRAM
        uint64_t memUsed = gpu.memory_used_mb.value_or(0);
        uint64_t memTotal = gpu.memory_total_mb.value_or(1);
        double memPct = memTotal > 0 ? (double)memUsed / memTotal * 100.0 : 0;
        addMetricBar("VRAM",
                     QString("%1 / %2 MB").arg(memUsed).arg(memTotal),
                     memPct, theme::colorMemory());

        // Temperature
        uint32_t temp = gpu.temperature_celsius.value_or(0);
        double tempPct = std::min(temp / 100.0 * 100.0, 100.0);
        addMetricBar("Temperature",
                     QString::fromUtf8("%1\u00B0C").arg(temp),
                     tempPct, theme::temperatureColor(temp));

        rowLayout->addLayout(metricsRow);
        m_gpuRowsLayout->addWidget(row);
    }

    if (m_mainWindow->snapshot().gpus.empty()) {
        auto* noGpu = new QLabel("No GPUs detected", m_gpuRowsWidget);
        noGpu->setStyleSheet(QString("color: %1; font-size: 14px; padding: 20px;")
                                 .arg(theme::textMuted().name()));
        noGpu->setAlignment(Qt::AlignCenter);
        m_gpuRowsLayout->addWidget(noGpu);
    }
}

void DashboardTab::updateCharts() {
    const auto& history = m_mainWindow->history();
    if (history.size() < 2) return;

    auto updateChart = [&](QChartView* view, auto seriesBuilder) {
        auto* chart = view->chart();
        chart->removeAllSeries();

        seriesBuilder(chart);

        // Remove old X axes and add new one
        for (auto* ax : chart->axes(Qt::Horizontal)) chart->removeAxis(ax);
        auto* axisX = new QValueAxis;
        axisX->setRange(0, history.size());
        axisX->setVisible(false);
        chart->addAxis(axisX, Qt::AlignBottom);
        for (auto* s : chart->series()) s->attachAxis(axisX);

        auto yAxes = chart->axes(Qt::Vertical);
        for (auto* s : chart->series()) {
            if (!yAxes.isEmpty()) s->attachAxis(yAxes[0]);
        }
    };

    // CPU & Memory chart
    updateChart(m_cpuMemChart, [&](QChart* chart) {
        auto* cpuSeries = new QLineSeries;
        cpuSeries->setName("CPU");
        cpuSeries->setColor(theme::colorCpu());
        auto* memSeries = new QLineSeries;
        memSeries->setName("Memory");
        memSeries->setColor(theme::colorMemory());

        int i = 0;
        for (const auto& pt : history.points()) {
            cpuSeries->append(i, pt.cpu_util);
            memSeries->append(i, pt.memory_percent);
            i++;
        }
        chart->addSeries(cpuSeries);
        chart->addSeries(memSeries);
    });

    // GPU Utilization chart
    updateChart(m_gpuUtilChart, [&](QChart* chart) {
        size_t gpuCount = m_mainWindow->snapshot().gpus.size();
        for (size_t g = 0; g < gpuCount; g++) {
            auto* series = new QLineSeries;
            series->setName(QString::fromStdString(m_mainWindow->snapshot().gpus[g].name));
            series->setColor(theme::gpuSeriesColor(g));
            int i = 0;
            for (const auto& pt : history.points()) {
                double val = (g < pt.gpu_util.size()) ? pt.gpu_util[g] : 0;
                series->append(i++, val);
            }
            chart->addSeries(series);
        }
    });

    // GPU VRAM chart
    updateChart(m_gpuMemChart, [&](QChart* chart) {
        size_t gpuCount = m_mainWindow->snapshot().gpus.size();
        for (size_t g = 0; g < gpuCount; g++) {
            auto* series = new QLineSeries;
            series->setName(QString::fromStdString(m_mainWindow->snapshot().gpus[g].name));
            series->setColor(theme::gpuSeriesColor(g));
            int i = 0;
            for (const auto& pt : history.points()) {
                double val = (g < pt.gpu_mem_percent.size()) ? pt.gpu_mem_percent[g] : 0;
                series->append(i++, val);
            }
            chart->addSeries(series);
        }
    });

    // GPU Temperature chart
    updateChart(m_gpuTempChart, [&](QChart* chart) {
        size_t gpuCount = m_mainWindow->snapshot().gpus.size();
        for (size_t g = 0; g < gpuCount; g++) {
            auto* series = new QLineSeries;
            series->setName(QString::fromStdString(m_mainWindow->snapshot().gpus[g].name));
            series->setColor(theme::gpuSeriesColor(g));
            int i = 0;
            for (const auto& pt : history.points()) {
                double val = (g < pt.gpu_temp.size()) ? pt.gpu_temp[g] : 0;
                series->append(i++, val);
            }
            chart->addSeries(series);
        }
    });
}

} // namespace gpuops
