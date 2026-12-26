#include "ui/Components.h"

#include <QFontMetrics>
#include <QEvent>
#include <QHelpEvent>
#include <QLabel>
#include <QPainter>
#include <QPaintEvent>
#include <QToolTip>
#include <QVBoxLayout>

#include <algorithm>
#include <array>

namespace craftflow::ui {
namespace {

QColor toneColor(const QString& tone) {
    if (tone == QStringLiteral("orange")) {
        return QColor("#B36015");
    }
    if (tone == QStringLiteral("green")) {
        return QColor("#087F73");
    }
    if (tone == QStringLiteral("red")) {
        return QColor("#DD5365");
    }
    if (tone == QStringLiteral("purple")) {
        return QColor("#545DC5");
    }
    return QColor("#2E60E8");
}

} // namespace

StatCard::StatCard(const QString& title, QWidget* parent) : QFrame(parent) {
    setObjectName(QStringLiteral("statCard"));
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(18, 13, 18, 13);
    layout->setSpacing(3);
    layout->setAlignment(Qt::AlignTop);

    auto* titleLabel = new QLabel(title, this);
    titleLabel->setObjectName(QStringLiteral("statTitle"));
    titleLabel->setWordWrap(true);
    m_value = new QLabel(QStringLiteral("0"), this);
    m_value->setObjectName(QStringLiteral("statValue"));
    m_hint = new QLabel(QStringLiteral("等待数据"), this);
    m_hint->setObjectName(QStringLiteral("statHint"));
    m_hint->setWordWrap(true);
    m_hint->setTextFormat(Qt::PlainText);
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
    setMinimumSize(220, 180);
    setMaximumHeight(208);
    setAccessibleName(QStringLiteral("报价延期风险分布"));
}

QSize RiskDonutWidget::sizeHint() const { return {336, 190}; }

void RiskDonutWidget::setCounts(int low, int medium, int high) {
    m_low = std::max(0, low);
    m_medium = std::max(0, medium);
    m_high = std::max(0, high);
    const QString description = m_low + m_medium + m_high
        ? QStringLiteral("低风险 %1 份，中风险 %2 份，高风险 %3 份").arg(m_low).arg(m_medium).arg(m_high)
        : QStringLiteral("暂无报价，录入供应商报价后可查看延期风险。");
    setAccessibleDescription(description);
    setToolTip(description);
    update();
}

void RiskDonutWidget::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const std::array<int, 3> counts{m_low, m_medium, m_high};
    const std::array<QColor, 3> colors{QColor("#0C9B89"), QColor("#416BED"), QColor("#DD5365")};
    const QStringList labels{QStringLiteral("低风险"), QStringLiteral("中风险"), QStringLiteral("高风险")};
    const int total = m_low + m_medium + m_high;
    const QFontMetrics fm(font());
    QFont bold = font();
    bold.setWeight(QFont::DemiBold);
    const QFontMetrics boldMetrics(bold);
    const int countWidth = boldMetrics.horizontalAdvance(QString::number(total)) + 6;
    const int legendWidth = 28 + fm.horizontalAdvance(labels.front()) + countWidth;
    const int gap = std::clamp(width() / 14, 14, 32);
    const int diameter = std::max(82, std::min({height() - 12, width() - legendWidth - gap,
                                                 qRound(width() * 0.53), 168}));
    const int stroke = std::clamp(diameter / 10, 9, 15);
    const int inset = std::max(0, (width() - diameter - gap - legendWidth - 80) / 2);
    const QRectF ring(inset + stroke / 2.0, (height() - diameter + stroke) / 2.0,
                      diameter - stroke, diameter - stroke);
    const int legendX = inset + diameter + gap;
    const int legendRight = width() - inset;
    painter.setPen(QPen(QColor("#E3EBF6"), stroke));
    painter.drawEllipse(ring);
    if (!total) {
        painter.setFont(bold);
        painter.setPen(QColor("#58718F"));
        painter.drawText(ring, Qt::AlignCenter, QStringLiteral("—"));
        const QRect info(legendX, 0, legendRight - legendX, height());
        painter.drawText(info, Qt::AlignLeft | Qt::AlignVCenter | Qt::TextWordWrap,
                         QStringLiteral("暂无报价\n请先录入\n供应商报价"));
        return;
    }

    // Leave a narrow seam between categories without hiding very small segments.
    const bool multiple = std::count_if(counts.begin(), counts.end(), [](int n) { return n > 0; }) > 1;
    int start = 90 * 16;
    for (int i = 0; i < 3; ++i) {
        if (!counts[i]) continue;
        const int span = qRound(360.0 * 16 * counts[i] / total);
        const int seam = multiple ? std::min(3 * 16, span / 4) : 0;
        painter.setPen(QPen(colors[i], stroke, Qt::SolidLine, Qt::FlatCap));
        painter.drawArc(ring, start - seam / 2, seam - span);
        start -= span;
    }

    const QString number = QString::number(total);
    QFont valueFont = bold;
    valueFont.setPixelSize(std::clamp(diameter / 5, 21, 33));
    const int innerWidth = diameter - 2 * stroke - 4;
    while (valueFont.pixelSize() > 11 && QFontMetrics(valueFont).horizontalAdvance(number) > innerWidth)
        valueFont.setPixelSize(valueFont.pixelSize() - 1);
    const int valueHeight = QFontMetrics(valueFont).height();
    const qreal valueTop = ring.center().y() - (valueHeight + fm.height()) / 2.0;
    painter.setFont(valueFont);
    painter.setPen(QColor("#182E4D"));
    painter.drawText(QRectF(ring.left(), valueTop, ring.width(), valueHeight), Qt::AlignCenter, number);
    painter.setFont(font());
    painter.setPen(QColor("#566D8C"));
    painter.drawText(QRectF(ring.left(), valueTop + valueHeight, ring.width(), fm.height()),
                     Qt::AlignCenter, QStringLiteral("报价"));

    const int rowHeight = std::clamp(height() / 5, 34, 46);
    const int pctWidth = fm.horizontalAdvance(QStringLiteral("100%")) + 12;
    const bool showShare = legendRight - legendX >= legendWidth + pctWidth;
    const int countRight = legendRight - (showShare ? pctWidth : 0);
    for (int i = 0; i < 3; ++i) {
        const int y = height() / 2 + (i - 1) * rowHeight;
        painter.setPen(Qt::NoPen);
        painter.setBrush(colors[i]);
        painter.drawEllipse(QPointF(legendX + 4, y), 4, 4);
        painter.setFont(font());
        painter.setPen(QColor("#435B7B"));
        painter.drawText(QRect(legendX + 15, y - rowHeight / 2, countRight - countWidth - legendX - 15, rowHeight),
                         Qt::AlignLeft | Qt::AlignVCenter, labels.at(i));
        if (showShare) {
            painter.setPen(QColor("#58718F"));
            painter.drawText(QRect(countRight, y - rowHeight / 2, pctWidth, rowHeight),
                             Qt::AlignRight | Qt::AlignVCenter,
                             QStringLiteral("%1%").arg(qRound(100.0 * counts[i] / total)));
        }
        painter.setFont(bold);
        painter.setPen(QColor("#182E4D"));
        painter.drawText(QRect(countRight - countWidth, y - rowHeight / 2, countWidth, rowHeight),
                         Qt::AlignRight | Qt::AlignVCenter, QString::number(counts[i]));
    }
}

RankedBarsWidget::RankedBarsWidget(QWidget* parent) : QWidget(parent) {
    setMouseTracking(true);
    setMinimumHeight(180);
    setMaximumHeight(208);
    setAccessibleName(QStringLiteral("供应商匹配度排行榜"));
}

QSize RankedBarsWidget::sizeHint() const { return {460, 192}; }

void RankedBarsWidget::setData(const QStringList& labels, const QVector<double>& values) {
    const int count = std::min(labels.size(), values.size());
    m_labels = labels.mid(0, count);
    m_values = values.mid(0, count);
    QStringList accessibleRows;
    for (int i = 0; i < std::min(m_labels.size(), m_values.size()); ++i)
        accessibleRows << QStringLiteral("%1，匹配度 %2 分")
                              .arg(m_labels.at(i)).arg(qRound(m_values.at(i)));
    setAccessibleDescription(accessibleRows.isEmpty()
        ? QStringLiteral("暂无可用供应商匹配数据。")
        : accessibleRows.join(QStringLiteral("；")));
    update();
}

QRect RankedBarsWidget::rowRect(int row) const {
    const int count = std::min(m_labels.size(), m_values.size());
    if (row < 0 || row >= count) return {};
    const int rowHeight = std::clamp((height() - 12) / count, 34, 42);
    const int top = (height() - rowHeight * count) / 2;
    return QRect(0, top + row * rowHeight, width(), rowHeight);
}

bool RankedBarsWidget::event(QEvent* event) {
    if (event->type() == QEvent::ToolTip) {
        auto* help = static_cast<QHelpEvent*>(event);
        const int count = std::min(m_labels.size(), m_values.size());
        for (int row = 0; row < count; ++row) {
            const QRect bounds = rowRect(row);
            if (bounds.contains(help->pos())) {
                QToolTip::showText(help->globalPos(),
                    QStringLiteral("%1\n匹配度 %2 / 100")
                        .arg(m_labels.at(row)).arg(qRound(m_values.at(row))),
                    this, bounds);
                return true;
            }
        }
        QToolTip::hideText();
        event->ignore();
        return true;
    }
    return QWidget::event(event);
}

void RankedBarsWidget::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    if (m_labels.isEmpty()) {
        painter.setPen(QColor("#69809B"));
        painter.drawText(rect().adjusted(14, 12, -14, -12),
                         Qt::AlignCenter | Qt::TextWordWrap,
                         QStringLiteral("暂无供应商匹配数据\n选择一个已立项项目后查看推荐"));
        return;
    }
    const int count = std::min(m_labels.size(), m_values.size());
    const int rowHeight = std::clamp((height() - 12) / count, 34, 42);
    const int top = (height() - rowHeight * count) / 2;
    const QFontMetrics fm(font());
    const int labelWidth = std::clamp(width() * 30 / 100, 96, 190);
    const int scoreWidth = fm.horizontalAdvance(QStringLiteral("100/100")) + 12;
    const int sidePadding = 12;
    const int barX = sidePadding + labelWidth;
    const int barWidth = std::max(34, width() - barX - scoreWidth - sidePadding);
    for (int i = 0; i < count; ++i) {
        const int y = top + i * rowHeight;
        const QRect labelRect(sidePadding, y, labelWidth - 6, rowHeight);
        painter.setPen(QColor("#304A69"));
        painter.drawText(labelRect, Qt::AlignVCenter | Qt::AlignLeft,
                         fm.elidedText(m_labels.at(i), Qt::ElideRight, labelRect.width()));
        const int barHeight = std::clamp(rowHeight / 3, 9, 13);
        const int barY = y + (rowHeight - barHeight) / 2;
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor("#E4EBF4"));
        painter.drawRoundedRect(QRectF(barX, barY, barWidth, barHeight), barHeight / 2.0, barHeight / 2.0);
        const double ratio = std::clamp(m_values.at(i) / 100.0, 0.0, 1.0);
        QLinearGradient barGradient(barX, 0, barX + barWidth, 0);
        barGradient.setColorAt(0.0, i == 0 ? QColor("#4C83F0") : QColor("#67A7E8"));
        barGradient.setColorAt(1.0, i == 0 ? QColor("#0C9B89") : QColor("#2E60E8"));
        painter.setBrush(barGradient);
        if (ratio > 0.0)
            painter.drawRoundedRect(QRectF(barX, barY, std::max(qreal(barHeight), barWidth * ratio),
                                           barHeight), barHeight / 2.0, barHeight / 2.0);
        QFont scoreFont = font();
        scoreFont.setWeight(QFont::DemiBold);
        painter.setPen(QColor("#182E4D"));
        painter.setFont(scoreFont);
        painter.drawText(QRect(width() - sidePadding - scoreWidth, y, scoreWidth, rowHeight),
                         Qt::AlignVCenter | Qt::AlignRight,
                         QStringLiteral("%1/100").arg(qRound(m_values.at(i))));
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

