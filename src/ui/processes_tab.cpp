#include "ui/processes_tab.h"
#include "ui/mainwindow.h"
#include "ui/widgets.h"
#include "ui/theme.h"

#include <QPushButton>
#include <QHeaderView>
#include <QMessageBox>
#include <algorithm>

#ifdef _WIN32
#include <windows.h>
#endif

namespace gpuops {

ProcessesTab::ProcessesTab(MainWindow* mainWindow, QWidget* parent)
    : QWidget(parent), m_mainWindow(mainWindow) {
    buildUi();
}

void ProcessesTab::buildUi() {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);

    // Header row
    auto* headerRow = new QHBoxLayout;
    m_headerLabel = new QLabel("Processes", this);
    m_headerLabel->setStyleSheet(QString("font-size: 20px; font-weight: bold; color: %1;")
                                     .arg(theme::textPrimary().name()));
    headerRow->addWidget(m_headerLabel);
    headerRow->addStretch();

    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText("Search processes...");
    m_searchEdit->setFixedWidth(250);
    connect(m_searchEdit, &QLineEdit::textChanged, this, &ProcessesTab::onSearchChanged);
    headerRow->addWidget(m_searchEdit);

    layout->addLayout(headerRow);

    // Table
    m_table = new QTableWidget(this);
    m_table->setColumnCount(8);
    m_table->setHorizontalHeaderLabels({"PID", "Name", "User", "CPU %", "RAM MB", "GPU Mem", "Status", ""});
    m_table->horizontalHeader()->setStretchLastSection(false);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_table->setColumnWidth(0, 70);
    m_table->setColumnWidth(2, 80);
    m_table->setColumnWidth(3, 70);
    m_table->setColumnWidth(4, 80);
    m_table->setColumnWidth(5, 90);
    m_table->setColumnWidth(6, 70);
    m_table->setColumnWidth(7, 60);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->verticalHeader()->setVisible(false);
    m_table->setSortingEnabled(false);

    connect(m_table->horizontalHeader(), &QHeaderView::sectionClicked, this, &ProcessesTab::onHeaderClicked);

    layout->addWidget(m_table);
}

void ProcessesTab::refresh() {
    populateTable();
}

void ProcessesTab::onSearchChanged(const QString& text) {
    m_searchText = text.toLower();
    populateTable();
}

void ProcessesTab::onHeaderClicked(int section) {
    if (section == 7) return; // Kill button column
    if (m_sortColumn == section) {
        m_sortAscending = !m_sortAscending;
    } else {
        m_sortColumn = section;
        m_sortAscending = false;
    }
    populateTable();
}

void ProcessesTab::populateTable() {
    m_table->setRowCount(0);

    auto processes = m_mainWindow->processes();
    int limit = m_mainWindow->settingsManager().settings().process_limit;
    bool showSys = m_mainWindow->settingsManager().settings().show_system_processes;

    // Filter
    std::vector<const ProcessInfo*> filtered;
    for (const auto& p : processes) {
        // Skip system processes
        if (!showSys && p.cpu_percent < 0.01f && p.memory_mb < 1) continue;

        // Search filter
        if (!m_searchText.isEmpty()) {
            QString name = QString::fromStdString(p.name).toLower();
            QString cmd = QString::fromStdString(p.command).toLower();
            QString user = QString::fromStdString(p.user).toLower();
            QString pidStr = QString::number(p.pid);
            if (!name.contains(m_searchText) && !cmd.contains(m_searchText) &&
                !user.contains(m_searchText) && !pidStr.contains(m_searchText)) {
                continue;
            }
        }

        filtered.push_back(&p);
        if ((int)filtered.size() >= limit) break;
    }

    // Sort
    std::sort(filtered.begin(), filtered.end(), [this](const ProcessInfo* a, const ProcessInfo* b) {
        // For descending order, swap a and b instead of negating the result
        // (negating violates strict weak ordering when values are equal)
        if (!m_sortAscending) std::swap(a, b);
        switch (m_sortColumn) {
        case 0: return a->pid < b->pid;
        case 1: return a->name < b->name;
        case 2: return a->user < b->user;
        case 3: return a->cpu_percent < b->cpu_percent;
        case 4: return a->memory_mb < b->memory_mb;
        case 5: return a->gpu_memory_mb.value_or(0) < b->gpu_memory_mb.value_or(0);
        case 6: return a->status < b->status;
        default: return a->memory_mb < b->memory_mb;
        }
    });

    m_headerLabel->setText(QString("Processes (%1)").arg(filtered.size()));

    m_table->setRowCount(filtered.size());
    for (int row = 0; row < (int)filtered.size(); ++row) {
        const auto& p = *filtered[row];

        auto* pidItem = new QTableWidgetItem(QString::number(p.pid));
        pidItem->setFont(QFont("Consolas", 9));
        m_table->setItem(row, 0, pidItem);

        m_table->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(p.name)));
        m_table->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(p.user)));

        auto* cpuItem = new QTableWidgetItem(QString::number(p.cpu_percent, 'f', 1));
        cpuItem->setForeground(theme::utilizationColor(p.cpu_percent));
        m_table->setItem(row, 3, cpuItem);

        m_table->setItem(row, 4, new QTableWidgetItem(QString::number(p.memory_mb)));

        auto* gpuMemItem = new QTableWidgetItem;
        if (p.gpu_memory_mb) {
            gpuMemItem->setText(QString("%1 MB").arg(*p.gpu_memory_mb));
            gpuMemItem->setForeground(theme::colorPurple());
        } else {
            gpuMemItem->setText("-");
            gpuMemItem->setForeground(theme::textMuted());
        }
        m_table->setItem(row, 5, gpuMemItem);

        auto* statusItem = new QTableWidgetItem(QString::fromStdString(p.status));
        statusItem->setForeground(theme::colorGreen());
        m_table->setItem(row, 6, statusItem);

        // Kill button
        auto* killBtn = new QPushButton("Kill", m_table);
        killBtn->setStyleSheet(QString(
            "QPushButton { background: transparent; color: %1; border: 1px solid %1; "
            "border-radius: 3px; padding: 2px 6px; font-size: 10px; }"
            "QPushButton:hover { background: %1; color: white; }")
            .arg(theme::colorRed().name()));
        uint32_t pid = p.pid;
        connect(killBtn, &QPushButton::clicked, this, [this, pid]() { onKillProcess(pid); });
        m_table->setCellWidget(row, 7, killBtn);
    }
}

void ProcessesTab::onKillProcess(uint32_t pid) {
    auto result = QMessageBox::question(this, "Terminate Process",
        QString("Terminate process %1?").arg(pid),
        QMessageBox::Yes | QMessageBox::No);

    if (result != QMessageBox::Yes) return;

#ifdef _WIN32
    HANDLE hProcess = OpenProcess(PROCESS_TERMINATE, FALSE, pid);
    if (hProcess) {
        bool ok = TerminateProcess(hProcess, 1);
        CloseHandle(hProcess);
        m_mainWindow->auditLog().log("terminate", QString("PID %1").arg(pid).toStdString(),
                                      ok ? "success" : "failed");
    } else {
        m_mainWindow->auditLog().log("terminate", QString("PID %1").arg(pid).toStdString(),
                                      "failed", "Could not open process");
    }
#endif
}

} // namespace gpuops
