#pragma once
#include <QWidget>
#include <QVBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QChart>

namespace gpuops {

class MainWindow;
class MetricCard;

class DashboardTab : public QScrollArea {
    Q_OBJECT
public:
    explicit DashboardTab(MainWindow* mainWindow, QWidget* parent = nullptr);
    void refresh();

private:
    void buildUi();
    void updateHostCards();
    void updateGpuRows();
    void updateCharts();

    MainWindow* m_mainWindow;
    QWidget* m_content = nullptr;
    QVBoxLayout* m_layout = nullptr;

    // Host metric cards
    QLabel* m_headerLabel = nullptr;
    MetricCard* m_cpuCard = nullptr;
    MetricCard* m_memCard = nullptr;
    MetricCard* m_diskCard = nullptr;
    MetricCard* m_netCard = nullptr;

    // GPU rows container
    QVBoxLayout* m_gpuRowsLayout = nullptr;
    QWidget* m_gpuRowsWidget = nullptr;

    // Charts
    QChartView* m_cpuMemChart = nullptr;
    QChartView* m_gpuUtilChart = nullptr;
    QChartView* m_gpuMemChart = nullptr;
    QChartView* m_gpuTempChart = nullptr;

    QLabel* m_uptimeLabel = nullptr;
};

} // namespace gpuops
