#include "ui/Components.h"

#include <QFontMetrics>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>
#include <QVBoxLayout>

#include <algorithm>

namespace craftflow::ui {
namespace {

QColor toneColor(const QString& tone) {
    if (tone == QStringLiteral("orange")) {
        return QColor("#ff7a45");
    }
    if (tone == QStringLiteral("green")) {
        return QColor("#16a085");
    }
    if (tone == QStringLiteral("red")) {
        return QColor("#e55454");
    }
    if (tone == QStringLiteral("purple")) {
        return QColor("#7467f2");
    }
    return QColor("#2f6fed");
}

} // namespace

StatCard::StatCard(const QString& title, QWidget* parent) : QFrame(parent) {
    setObjectName(QStringLiteral("statCard"));
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(22, 18, 22, 18);
    layout->setSpacing(6);

    auto* titleLabel = new QLabel(title, this);
    titleLabel->setObjectName(QStringLiteral("statTitle"));
    m_value = new QLabel(QStringLiteral("0"), this);
    m_value->setObjectName(QStringLiteral("statValue"));
    m_hint = new QLabel(QStringLiteral("等待数据"), this);
    m_hint->setObjectName(QStringLiteral("statHint"));
    layout->addWidget(titleLabel);
    layout->addWidget(m_value);
    layout->addWidget(m_hint);
}

void StatCard::setValue(const QString& value, const QString& hint, const QString& tone) {
    m_value->setText(value);
    m_hint->setText(hint);
    const QColor color = toneColor(tone);
    m_value->setStyleSheet(QStringLiteral("color:%1;").arg(color.name()));
}

RiskDonutWidget::RiskDonutWidget(QWidget* parent) : QWidget(parent) {
    setMinimumSize(250, 230);
}

QSize RiskDonutWidget::sizeHint() const { return {270, 230}; }

void RiskDonutWidget::setCounts(int low, int medium, int high) {
    m_low = std::max(0, low);
    m_medium = std::max(0, medium);
    m_high = std::max(0, high);
    update();
}

void RiskDonutWidget::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const int side = std::min(width(), height()) - 34;
    const QRectF circle((width() - side) / 2.0, (height() - side) / 2.0 - 8, side, side);
    QPen backgroundPen(QColor("#e9eef6"), 18, Qt::SolidLine, Qt::RoundCap);
    painter.setPen(backgroundPen);
    painter.drawArc(circle.adjusted(10, 10, -10, -10), 0, 360 * 16);

    const QVector<int> counts = {m_low, m_medium, m_high};
    const QVector<QColor> colors = {QColor("#16a085"), QColor("#f6a723"), QColor("#e55454")};
    const int total = m_low + m_medium + m_high;
    int startAngle = 90 * 16;
    if (total > 0) {
        for (int i = 0; i < counts.size(); ++i) {
            if (counts[i] <= 0) {
                continue;
            }
            const int span = -static_cast<int>(360.0 * counts[i] / total * 16.0);
            QPen segment(colors[i], 18, Qt::SolidLine, Qt::RoundCap);
            painter.setPen(segment);
            painter.drawArc(circle.adjusted(10, 10, -10, -10), startAngle, span);
            startAngle += span;
        }
    }
    painter.setPen(QColor("#10233f"));
    QFont valueFont = font();
    valueFont.setPixelSize(32);
    valueFont.setBold(true);
    painter.setFont(valueFont);
    painter.drawText(circle.adjusted(0, -10, 0, -10), Qt::AlignCenter, QString::number(total));
    QFont captionFont = font();
    captionFont.setPixelSize(12);
    painter.setFont(captionFont);
    painter.setPen(QColor("#7b8ba4"));
    painter.drawText(circle.adjusted(0, 36, 0, 36), Qt::AlignCenter, QStringLiteral("延期风险报价"));

    const QStringList labels = {QStringLiteral("低延期"), QStringLiteral("中延期"), QStringLiteral("高延期")};
    const int legendY = height() - 20;
    const int itemWidth = width() / 3;
    for (int i = 0; i < 3; ++i) {
        const int x = i * itemWidth + 10;
        painter.setPen(Qt::NoPen);
        painter.setBrush(colors[i]);
        painter.drawRoundedRect(QRectF(x, legendY, 8, 8), 4, 4);
        painter.setPen(QColor("#52637d"));
        painter.drawText(QRect(x + 14, legendY - 7, itemWidth - 18, 22), Qt::AlignVCenter,
                         QStringLiteral("%1 %2").arg(labels[i]).arg(counts[i]));
    }
}

RankedBarsWidget::RankedBarsWidget(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(220);
}

QSize RankedBarsWidget::sizeHint() const { return {460, 230}; }

void RankedBarsWidget::setData(const QStringList& labels, const QVector<double>& values) {
    m_labels = labels;
    m_values = values;
    update();
}

void RankedBarsWidget::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    if (m_labels.isEmpty()) {
        painter.setPen(QColor("#8190a7"));
        painter.drawText(rect(), Qt::AlignCenter, QStringLiteral("暂无可视化数据"));
        return;
    }
    const int count = std::min(m_labels.size(), m_values.size());
    const int rowHeight = std::max(36, (height() - 20) / std::max(1, count));
    const int labelWidth = std::min(130, width() / 3);
    for (int i = 0; i < count; ++i) {
        const int y = 10 + i * rowHeight;
        painter.setPen(QColor("#38506f"));
        painter.drawText(QRect(0, y, labelWidth - 10, rowHeight - 8), Qt::AlignVCenter | Qt::AlignLeft,
                         QFontMetrics(font()).elidedText(m_labels.at(i), Qt::ElideRight, labelWidth - 12));
        const int barX = labelWidth;
        const int barWidth = std::max(80, width() - labelWidth - 48);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor("#edf2f8"));
        painter.drawRoundedRect(QRectF(barX, y + 9, barWidth, 12), 6, 6);
        const double ratio = std::clamp(m_values.at(i) / 100.0, 0.0, 1.0);
        painter.setBrush(i == 0 ? QColor("#ff7a45") : QColor("#2f6fed"));
        painter.drawRoundedRect(QRectF(barX, y + 9, barWidth * ratio, 12), 6, 6);
        painter.setPen(QColor("#51627d"));
        painter.drawText(QRect(barX + barWidth + 6, y + 1, 42, 28), Qt::AlignVCenter | Qt::AlignRight,
                         QString::number(m_values.at(i), 'f', 0));
    }
}

QLabel* makePill(const QString& text, const QString& tone) {
    auto* label = new QLabel(text);
    label->setAlignment(Qt::AlignCenter);
    label->setProperty("tone", tone);
    label->setStyleSheet(QStringLiteral(
        "QLabel { border-radius: 10px; padding: 3px 10px; font-weight:600; "
        "background:%1; color:%2; }")
        .arg(tone == QStringLiteral("green") ? QStringLiteral("#e5f7f1")
             : tone == QStringLiteral("red") ? QStringLiteral("#fff0ef")
             : tone == QStringLiteral("orange") ? QStringLiteral("#fff3e9")
             : QStringLiteral("#edf3ff"),
             tone == QStringLiteral("green") ? QStringLiteral("#16866f")
             : tone == QStringLiteral("red") ? QStringLiteral("#c94141")
             : tone == QStringLiteral("orange") ? QStringLiteral("#c75b27")
             : QStringLiteral("#2d5fc5")));
    return label;
}

QString riskTone(int riskLevel) {
    if (riskLevel == 2) {
        return QStringLiteral("red");
    }
    if (riskLevel == 1) {
        return QStringLiteral("orange");
    }
    return QStringLiteral("green");
}

} // namespace craftflow::ui

