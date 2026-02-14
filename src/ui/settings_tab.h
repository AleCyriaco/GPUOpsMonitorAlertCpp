#pragma once
#include <QWidget>
#include <QVBoxLayout>
#include <QScrollArea>

namespace gpuops {

class MainWindow;

class SettingsTab : public QWidget {
    Q_OBJECT
public:
    explicit SettingsTab(MainWindow* mainWindow, QWidget* parent = nullptr);

private:
    void buildUi();

    MainWindow* m_mainWindow;
};

} // namespace gpuops
