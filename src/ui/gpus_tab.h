#pragma once
#include <QWidget>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QStackedWidget>
#include <QLabel>
#include <QTableWidget>
#include <QtCharts/QChartView>

namespace gpuops {

class MainWindow;

class GpusTab : public QWidget {
    Q_OBJECT
public:
    explicit GpusTab(MainWindow* mainWindow, QWidget* parent = nullptr);
    void refresh();

private:
    void buildListView();
    void buildDetailView();
    void showDetail(uint32_t gpuId);
    void showList();
    void refreshList();
    void refreshDetail();

    MainWindow* m_mainWindow;
    QStackedWidget* m_stack = nullptr;

    // List view
    QScrollArea* m_listScroll = nullptr;
    QWidget* m_listContent = nullptr;
    QVBoxLayout* m_listLayout = nullptr;
    QLabel* m_listHeader = nullptr;
    QVBoxLayout* m_gpuCardsLayout = nullptr;

    // Detail view
    QScrollArea* m_detailScroll = nullptr;
    QWidget* m_detailContent = nullptr;
    QVBoxLayout* m_detailLayout = nullptr;
    uint32_t m_selectedGpuId = 0;
};

} // namespace gpuops
