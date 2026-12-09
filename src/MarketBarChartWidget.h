#pragma once
#include "Theme.h"
#include <QStringList>
#include <QVector>
#include <QWidget>

class QBarCategoryAxis;
class QBarSeries;
class QBarSet;
class QChart;
class QChartView;
class QValueAxis;

class MarketBarChartWidget : public QWidget {
    Q_OBJECT
public:
    explicit MarketBarChartWidget(QWidget* parent = nullptr);

    void setVolumes(const QStringList& tickers, const QVector<double>& volumesK);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

private:
    void applyTheme(Theme::Mode mode);

    QChart*           m_chart;
    QChartView*       m_view;
    QBarSeries*       m_series;
    QBarSet*          m_set;
    QBarCategoryAxis* m_axisX;
    QValueAxis*       m_axisY;
};
