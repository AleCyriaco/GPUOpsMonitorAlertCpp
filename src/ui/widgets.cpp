#include "ui/widgets.h"
#include "ui/theme.h"

namespace gpuops {

MetricCard::MetricCard(const QString& title, QWidget* parent) : QFrame(parent) {
    setFrameStyle(QFrame::StyledPanel);
    setStyleSheet(QString(
        "MetricCard { background: %1; border: 1px solid %2; border-radius: %3px; padding: %4px; }")
        .arg(theme::bgCard().name(), theme::border().name())
        .arg(theme::CARD_ROUNDING)
        .arg(theme::CARD_PADDING));

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(theme::CARD_PADDING, theme::CARD_PADDING,
                               theme::CARD_PADDING, theme::CARD_PADDING);
    layout->setSpacing(4);

    m_titleLabel = new QLabel(title, this);
    m_titleLabel->setStyleSheet(QString("color: %1; font-size: 11px;").arg(theme::textMuted().name()));
    layout->addWidget(m_titleLabel);

    auto* valueRow = new QHBoxLayout;
    valueRow->setSpacing(4);

    m_valueLabel = new QLabel("--", this);
    m_valueLabel->setStyleSheet(QString("color: %1; font-size: 22px; font-weight: bold;")
                                    .arg(theme::textPrimary().name()));
    valueRow->addWidget(m_valueLabel);

    m_unitLabel = new QLabel("", this);
    m_unitLabel->setStyleSheet(QString("color: %1; font-size: 13px;").arg(theme::textMuted().name()));
    valueRow->addWidget(m_unitLabel);
    valueRow->addStretch();

    layout->addLayout(valueRow);

    m_subtitleLabel = new QLabel("", this);
    m_subtitleLabel->setStyleSheet(QString("color: %1; font-size: 10px;").arg(theme::textMuted().name()));
    m_subtitleLabel->hide();
    layout->addWidget(m_subtitleLabel);

    m_progressBar = new QProgressBar(this);
    m_progressBar->setTextVisible(false);
    m_progressBar->setFixedHeight(4);
    m_progressBar->setRange(0, 100);
    m_progressBar->hide();
    layout->addWidget(m_progressBar);
}

void MetricCard::setValue(const QString& value, const QString& unit,
                          const QString& subtitle, QColor color) {
    m_valueLabel->setText(value);
    m_valueLabel->setStyleSheet(QString("color: %1; font-size: 22px; font-weight: bold;").arg(color.name()));
    m_unitLabel->setText(unit);
    if (subtitle.isEmpty()) {
        m_subtitleLabel->hide();
    } else {
        m_subtitleLabel->setText(subtitle);
        m_subtitleLabel->show();
    }
}

void MetricCard::setProgress(double percent) {
    if (percent < 0) {
        m_progressBar->hide();
    } else {
        m_progressBar->setValue(static_cast<int>(percent));
        m_progressBar->show();
    }
}

void MetricCard::setColor(QColor color) {
    m_progressBar->setStyleSheet(QString(
        "QProgressBar { background: %1; border: none; border-radius: 2px; }"
        "QProgressBar::chunk { background: %2; border-radius: 2px; }")
        .arg(theme::bgHover().name(), color.name()));
}

StatusBadge::StatusBadge(const QString& text, QColor color, QWidget* parent) : QLabel(text, parent) {
    setStyleSheet(QString(
        "background: %1; color: white; padding: 2px 8px; border-radius: 4px; font-size: 11px;")
        .arg(color.name()));
}

QString formatBytesPerSec(uint64_t bytes) {
    if (bytes >= 1073741824) return QString::number(bytes / 1073741824.0, 'f', 1) + " GB/s";
    if (bytes >= 1048576) return QString::number(bytes / 1048576.0, 'f', 1) + " MB/s";
    if (bytes >= 1024) return QString::number(bytes / 1024.0, 'f', 1) + " KB/s";
    return QString::number(bytes) + " B/s";
}

QString formatUptime(uint64_t seconds) {
    uint64_t days = seconds / 86400;
    uint64_t hours = (seconds % 86400) / 3600;
    uint64_t mins = (seconds % 3600) / 60;
    QString result;
    if (days > 0) result += QString::number(days) + "d ";
    if (hours > 0 || days > 0) result += QString::number(hours) + "h ";
    result += QString::number(mins) + "m";
    return result;
}

} // namespace gpuops
