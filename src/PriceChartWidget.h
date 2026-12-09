#pragma once
#include "MarketSimulator.h"
#include "Theme.h"
#include <QString>
#include <QWidget>

class QChart;
class QChartView;
class QCandlestickSeries;
class QLineSeries;
class QValueAxis;

class PriceChartWidget : public QWidget {
    Q_OBJECT
public:
    explicit PriceChartWidget(QWidget* parent = nullptr);

    void setSeries(const QString& title, const MarketSeries& series);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void applyTheme(Theme::Mode mode);
    void applySeriesColors();

    QChart*             m_chart;
    QChartView*         m_view;
    QCandlestickSeries* m_candles;
    QLineSeries*        m_smaLine;
    QValueAxis*         m_axisX;
    QValueAxis*         m_axisY;
};
