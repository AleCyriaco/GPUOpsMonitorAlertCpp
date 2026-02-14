#pragma once
#include <QWidget>
#include <QVBoxLayout>
#include <QTableWidget>
#include <QLineEdit>
#include <QLabel>

namespace gpuops {

class MainWindow;

class ProcessesTab : public QWidget {
    Q_OBJECT
public:
    explicit ProcessesTab(MainWindow* mainWindow, QWidget* parent = nullptr);
    void refresh();

private slots:
    void onSearchChanged(const QString& text);
    void onHeaderClicked(int section);
    void onKillProcess(uint32_t pid);

private:
    void buildUi();
    void populateTable();

    MainWindow* m_mainWindow;
    QLabel* m_headerLabel = nullptr;
    QLineEdit* m_searchEdit = nullptr;
    QTableWidget* m_table = nullptr;

    int m_sortColumn = 4; // RAM by default
    bool m_sortAscending = false;
    QString m_searchText;
};

} // namespace gpuops
