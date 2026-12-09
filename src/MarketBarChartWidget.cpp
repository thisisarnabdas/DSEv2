#include "MarketBarChartWidget.h"
#include <QBarCategoryAxis>
#include <QBarSeries>
#include <QBarSet>
#include <QChart>
#include <QChartView>
#include <QFrame>
#include <QPainter>
#include <QVBoxLayout>
#include <QValueAxis>
#include <algorithm>

MarketBarChartWidget::MarketBarChartWidget(QWidget* parent) : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    m_chart = new QChart();
    m_chart->setAnimationOptions(QChart::NoAnimation);
    m_chart->setTitle("Live Trading Volume (K Shares)");
    m_chart->setMargins(QMargins(6, 6, 6, 6));
    m_chart->legend()->setVisible(false);

    m_set = new QBarSet("Volume (K)", m_chart);
    m_series = new QBarSeries(m_chart);
    m_series->append(m_set);
    m_chart->addSeries(m_series);

    m_axisX = new QBarCategoryAxis(m_chart);
    m_chart->addAxis(m_axisX, Qt::AlignBottom);
    m_series->attachAxis(m_axisX);

    m_axisY = new QValueAxis(m_chart);
    m_axisY->setLabelFormat("%.0f K");
    m_chart->addAxis(m_axisY, Qt::AlignLeft);
    m_series->attachAxis(m_axisY);

    m_view = new QChartView(m_chart, this);
    m_view->setRenderHint(QPainter::Antialiasing, true);
    m_view->setFrameShape(QFrame::NoFrame);

    auto* lay = new QVBoxLayout(this);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->addWidget(m_view);

    connect(&Theme::instance(), &Theme::changed, this, &MarketBarChartWidget::applyTheme);
    applyTheme(Theme::instance().mode());
}

QSize MarketBarChartWidget::sizeHint() const { return QSize(640, 210); }
QSize MarketBarChartWidget::minimumSizeHint() const { return QSize(320, 170); }

void MarketBarChartWidget::applyTheme(Theme::Mode mode)
{
    m_chart->setTheme(mode == Theme::Mode::Dark ? QChart::ChartThemeDark : QChart::ChartThemeLight);
    m_set->setColor(QColor(0x29, 0x80, 0xb9));
}

void MarketBarChartWidget::setVolumes(const QStringList& tickers, const QVector<double>& volumesK)
{
    m_set->remove(0, m_set->count());
    m_axisX->clear();
    m_axisX->append(tickers);

    double maxV = 10.0;
    for (double v : volumesK) {
        m_set->append(v);
        if (v > maxV) maxV = v;
    }
    m_axisY->setRange(0.0, maxV * 1.15);
}
