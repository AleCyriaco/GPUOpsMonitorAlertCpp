#pragma once
#include <QWidget>
#include <QVBoxLayout>
#include <QTabWidget>
#include <QLabel>
#include <QScrollArea>

namespace gpuops {

class MainWindow;

class AlertsTab : public QWidget {
    Q_OBJECT
public:
    explicit AlertsTab(MainWindow* mainWindow, QWidget* parent = nullptr);

private slots:
    void refreshRules();
    void refreshHistory();
    void onAddRule();

private:
    void buildUi();

    MainWindow* m_mainWindow;
    QTabWidget* m_subTabs = nullptr;

    // Rules tab
    QScrollArea* m_rulesScroll = nullptr;
    QWidget* m_rulesContent = nullptr;
    QVBoxLayout* m_rulesLayout = nullptr;

    // History tab
    QScrollArea* m_historyScroll = nullptr;
    QWidget* m_historyContent = nullptr;
    QVBoxLayout* m_historyLayout = nullptr;
};

} // namespace gpuops
