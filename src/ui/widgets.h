#pragma once
#include <QWidget>
#include <QLabel>
#include <QProgressBar>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QString>
#include <QColor>

namespace gpuops {

class MetricCard : public QFrame {
    Q_OBJECT
public:
    explicit MetricCard(const QString& title, QWidget* parent = nullptr);
    void setValue(const QString& value, const QString& unit = "",
                 const QString& subtitle = "", QColor color = QColor(255, 255, 255));
    void setProgress(double percent); // -1 to hide
    void setColor(QColor color);

private:
    QLabel* m_titleLabel;
    QLabel* m_valueLabel;
    QLabel* m_unitLabel;
    QLabel* m_subtitleLabel;
    QProgressBar* m_progressBar;
};

class StatusBadge : public QLabel {
    Q_OBJECT
public:
    StatusBadge(const QString& text, QColor color, QWidget* parent = nullptr);
};

// Helper functions
QString formatBytesPerSec(uint64_t bytes);
QString formatUptime(uint64_t seconds);

} // namespace gpuops
