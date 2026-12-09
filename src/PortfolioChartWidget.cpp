#include "PortfolioChartWidget.h"
#include <QChart>
#include <QChartView>
#include <QFrame>
#include <QPainter>
#include <QPieSeries>
#include <QPieSlice>
#include <QVBoxLayout>

PortfolioChartWidget::PortfolioChartWidget(QWidget* parent) : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    m_chart = new QChart();
    m_chart->setAnimationOptions(QChart::NoAnimation);
    m_chart->setTitle("Allocation");
    m_chart->setMargins(QMargins(4, 4, 4, 4));
    m_chart->legend()->setVisible(false);

    m_pie = new QPieSeries(m_chart);
    m_pie->setHoleSize(0.42);
    m_chart->addSeries(m_pie);

    m_view = new QChartView(m_chart, this);
    m_view->setRenderHint(QPainter::Antialiasing, true);
    m_view->setFrameShape(QFrame::NoFrame);

    auto* lay = new QVBoxLayout(this);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->addWidget(m_view);

    connect(&Theme::instance(), &Theme::changed, this, &PortfolioChartWidget::applyTheme);
    applyTheme(Theme::instance().mode());
    setHoldings({});
}

QSize PortfolioChartWidget::sizeHint() const { return QSize(230, 185); }
QSize PortfolioChartWidget::minimumSizeHint() const { return QSize(200, 170); }

void PortfolioChartWidget::applyTheme(Theme::Mode mode)
{
    m_chart->setTheme(mode == Theme::Mode::Dark ? QChart::ChartThemeDark : QChart::ChartThemeLight);
}

void PortfolioChartWidget::setHoldings(const QVector<QPair<QString, double>>& slices)
{
    m_pie->clear();

    double total = 0.0;
    for (const auto& s : slices) {
        if (s.second > 0.0) total += s.second;
    }

    if (total <= 0.0) {
        auto* emptySlice = m_pie->append("No Holdings", 1.0);
        emptySlice->setLabelVisible(true);
        emptySlice->setColor(QColor(0x7f, 0x8c, 0x8d));
        return;
    }

    for (const auto& s : slices) {
        if (s.second <= 0.0) continue;
        const double pct = (s.second / total) * 100.0;
        auto* sl = m_pie->append(QString("%1 %2%").arg(s.first).arg(pct, 0, 'f', 0), s.second);
        sl->setLabelVisible(pct >= 6.0);
    }
}
