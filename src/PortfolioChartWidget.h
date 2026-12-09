#pragma once
#include "Theme.h"
#include <QPair>
#include <QString>
#include <QVector>
#include <QWidget>

class QChart;
class QChartView;
class QPieSeries;

class PortfolioChartWidget : public QWidget {
    Q_OBJECT
public:
    explicit PortfolioChartWidget(QWidget* parent = nullptr);

    void setHoldings(const QVector<QPair<QString, double>>& slices);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

private:
    void applyTheme(Theme::Mode mode);

    QChart*     m_chart;
    QChartView* m_view;
    QPieSeries* m_pie;
};
