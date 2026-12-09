#include "PriceChartWidget.h"
#include "Money.h"
#include <QCandlestickSeries>
#include <QCandlestickSet>
#include <QChart>
#include <QChartView>
#include <QEvent>
#include <QFrame>
#include <QLineSeries>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QVBoxLayout>
#include <QValueAxis>
#include <algorithm>
#include <numeric>

PriceChartWidget::PriceChartWidget(QWidget* parent) : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    m_chart = new QChart();
    m_chart->setAnimationOptions(QChart::NoAnimation);
    m_chart->setMargins(QMargins(6, 6, 6, 6));
    m_chart->legend()->setVisible(true);
    m_chart->legend()->setAlignment(Qt::AlignBottom);

    m_candles = new QCandlestickSeries(m_chart);
    m_candles->setName("OHLC");
    m_candles->setBodyWidth(0.65);

    m_smaLine = new QLineSeries(m_chart);
    m_smaLine->setName("SMA-5");

    m_chart->addSeries(m_candles);
    m_chart->addSeries(m_smaLine);

    m_axisX = new QValueAxis(m_chart);
    m_axisX->setLabelsVisible(false);
    m_axisX->setTickCount(6);
    m_chart->addAxis(m_axisX, Qt::AlignBottom);
    m_candles->attachAxis(m_axisX);
    m_smaLine->attachAxis(m_axisX);

    m_axisY = new QValueAxis(m_chart);
    m_axisY->setLabelFormat("%.2f");
    m_axisY->setTitleText("৳");
    m_chart->addAxis(m_axisY, Qt::AlignRight);
    m_candles->attachAxis(m_axisY);
    m_smaLine->attachAxis(m_axisY);

    m_view = new QChartView(m_chart, this);
    m_view->setRenderHint(QPainter::Antialiasing, true);
    m_view->setFrameShape(QFrame::NoFrame);
    m_view->setRubberBand(QChartView::HorizontalRubberBand);
    m_view->setToolTip("Drag horizontally to zoom; double-click or right-click to reset zoom");
    m_view->viewport()->installEventFilter(this);

    auto* lay = new QVBoxLayout(this);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->addWidget(m_view);

    connect(&Theme::instance(), &Theme::changed, this, &PriceChartWidget::applyTheme);
    applyTheme(Theme::instance().mode());
}

QSize PriceChartWidget::sizeHint() const { return QSize(440, 220); }
QSize PriceChartWidget::minimumSizeHint() const { return QSize(260, 150); }

bool PriceChartWidget::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_view->viewport()) {
        if (event->type() == QEvent::MouseButtonDblClick) {
            m_chart->zoomReset();
            return true;
        }
        if (event->type() == QEvent::MouseButtonPress) {
            auto* me = static_cast<QMouseEvent*>(event);
            if (me->button() == Qt::RightButton) {
                m_chart->zoomReset();
                return true;
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}

void PriceChartWidget::applyTheme(Theme::Mode mode)
{
    m_chart->setTheme(mode == Theme::Mode::Dark ? QChart::ChartThemeDark : QChart::ChartThemeLight);
    applySeriesColors();
}

void PriceChartWidget::applySeriesColors()
{
    const QColor upColor(0x27, 0xae, 0x60);
    const QColor dnColor(0xe7, 0x4c, 0x3c);
    m_candles->setIncreasingColor(upColor);
    m_candles->setDecreasingColor(dnColor);
    m_candles->setBodyOutlineVisible(false);

    QPen smaPen(QColor(0xf3, 0x9c, 0x12), 2.0);
    m_smaLine->setPen(smaPen);
}

void PriceChartWidget::setSeries(const QString& title, const MarketSeries& series)
{
    const QString headerTitle = title.isEmpty() ? QStringLiteral("Price Chart") : title;
    const double pct = (series.openPrice > 0)
        ? (static_cast<double>(series.currentPrice - series.openPrice) /
           static_cast<double>(series.openPrice)) * 100.0
        : 0.0;
    m_chart->setTitle(QString("%1   ৳ %2 (%3%4%)")
                          .arg(headerTitle, Money::toTakaString(series.currentPrice),
                               pct >= 0.0 ? "+" : "", QString::number(pct, 'f', 2)));

    m_candles->clear();
    m_smaLine->clear();

    const int n = series.candles.size();
    if (n <= 0) {
        m_axisX->setRange(0, 1);
        m_axisY->setRange(0, 100);
        return;
    }

    double minY = static_cast<double>(series.candles.first().low) / 100.0;
    double maxY = static_cast<double>(series.candles.first().high) / 100.0;

    QList<QCandlestickSet*> sets;
    sets.reserve(n);
    QList<QPointF> smaPts;
    smaPts.reserve(n);

    for (int i = 0; i < n; ++i) {
        const Candle& cd = series.candles[i];
        const double o = static_cast<double>(cd.open)  / 100.0;
        const double h = static_cast<double>(cd.high)  / 100.0;
        const double l = static_cast<double>(cd.low)   / 100.0;
        const double c = static_cast<double>(cd.close) / 100.0;

        if (l < minY) minY = l;
        if (h > maxY) maxY = h;

        sets.append(new QCandlestickSet(o, h, l, c, static_cast<qreal>(i), m_candles));

        const int winStart = std::max(0, i - 4);
        double sum = 0.0;
        for (int j = winStart; j <= i; ++j) {
            sum += static_cast<double>(series.candles[j].close) / 100.0;
        }
        smaPts.append(QPointF(static_cast<qreal>(i), sum / static_cast<double>(i - winStart + 1)));
    }

    m_candles->append(sets);
    m_smaLine->replace(smaPts);

    if (minY == maxY) {
        minY = std::max(0.0, minY - 1.0);
        maxY += 1.0;
    } else {
        const double pad = std::max(0.25, (maxY - minY) * 0.1);
        minY = std::max(0.0, minY - pad);
        maxY += pad;
    }

    m_axisX->setRange(-0.6, static_cast<qreal>(n - 1) + 0.6);
    m_axisY->setRange(minY, maxY);
    applySeriesColors();
}
