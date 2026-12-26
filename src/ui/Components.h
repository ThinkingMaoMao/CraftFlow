#pragma once

#include <QColor>
#include <QFrame>
#include <QStringList>
#include <QVector>
#include <QWidget>

class QLabel;

namespace craftflow::ui {

class StatCard final : public QFrame {
public:
    explicit StatCard(const QString& title, QWidget* parent = nullptr);
    void setValue(const QString& value, const QString& hint, const QString& tone = QStringLiteral("blue"));

private:
    QLabel* m_value = nullptr;
    QLabel* m_hint = nullptr;
};

class RiskDonutWidget final : public QWidget {
public:
    explicit RiskDonutWidget(QWidget* parent = nullptr);
    QSize sizeHint() const override;
    void setCounts(int low, int medium, int high);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    int m_low = 0;
    int m_medium = 0;
    int m_high = 0;
};

class RankedBarsWidget final : public QWidget {
public:
    explicit RankedBarsWidget(QWidget* parent = nullptr);
    QSize sizeHint() const override;
    void setData(const QStringList& labels, const QVector<double>& values);

protected:
    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    QRect rowRect(int row) const;
    QStringList m_labels;
    QVector<double> m_values;
};

QLabel* makePill(const QString& text, const QString& tone = QStringLiteral("neutral"));
QString riskTone(int riskLevel);

} // namespace craftflow::ui

