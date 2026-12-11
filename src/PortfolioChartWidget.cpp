#include "PortfolioChartWidget.h"
#include <QChart>
#include <QChartView>
#include <QCursor>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPen>
#include <QPieSeries>
#include <QPieSlice>
#include <QPixmap>
#include <QScrollArea>
#include <QScrollBar>
#include <QToolTip>
#include <QVBoxLayout>
#include <algorithm>
#include <array>

namespace {

const std::array<QColor, 12> kSliceColors = {{
    QColor(0x29, 0x80, 0xb9),
    QColor(0x27, 0xae, 0x60),
    QColor(0xf3, 0x9c, 0x12),
    QColor(0x8e, 0x44, 0xad),
    QColor(0xe7, 0x4c, 0x3c),
    QColor(0x16, 0xa0, 0x85),
    QColor(0x3f, 0x51, 0xb5),
    QColor(0xd3, 0x54, 0x00),
    QColor(0x00, 0xac, 0xc1),
    QColor(0xd8, 0x1b, 0x60),
    QColor(0x7c, 0xb3, 0x42),
    QColor(0x60, 0x7d, 0x8b)
}};

void clearLayout(QLayout* lay)
{
    while (QLayoutItem* it = lay->takeAt(0)) {
        if (auto* w = it->widget()) w->deleteLater();
        if (auto* l = it->layout()) clearLayout(l);
        delete it;
    }
}

QPixmap makeSwatchPixmap(const QColor& color)
{
    QPixmap pm(20, 20);
    pm.setDevicePixelRatio(2.0);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawEllipse(QRectF(1.0, 1.0, 8.0, 8.0));
    return pm;
}

} // namespace

PortfolioChartWidget::PortfolioChartWidget(QWidget* parent) : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    m_chart = new QChart();
    m_chart->setAnimationOptions(QChart::NoAnimation);
    m_chart->setTitle("Allocation");
    m_chart->setMargins(QMargins(2, 2, 2, 2));
    m_chart->legend()->setVisible(false);

    m_pie = new QPieSeries(m_chart);
    m_pie->setPieSize(0.82);
    m_pie->setHoleSize(0.46);
    m_chart->addSeries(m_pie);

    m_view = new QChartView(m_chart, this);
    m_view->setRenderHint(QPainter::Antialiasing, true);
    m_view->setFrameShape(QFrame::NoFrame);
    m_view->setMinimumHeight(140);
    m_view->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    m_legendScroll = new QScrollArea(this);
    m_legendScroll->setObjectName("portfolioLegendScroll");
    m_legendScroll->setFrameShape(QFrame::NoFrame);
    m_legendScroll->setWidgetResizable(true);
    m_legendScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_legendScroll->setMinimumHeight(76);
    m_legendScroll->setMaximumHeight(118);

    auto* legendInner = new QWidget(m_legendScroll);
    m_legendLay = new QVBoxLayout(legendInner);
    m_legendLay->setContentsMargins(4, 2, 4, 2);
    m_legendLay->setSpacing(3);
    m_legendLay->addStretch(1);
    m_legendScroll->setWidget(legendInner);

    auto* lay = new QVBoxLayout(this);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(4);
    lay->addWidget(m_view);
    lay->addWidget(m_legendScroll);

    connect(&Theme::instance(), &Theme::changed, this, &PortfolioChartWidget::applyTheme);
    applyTheme(Theme::instance().mode());
    setHoldings({});
}

QSize PortfolioChartWidget::sizeHint() const { return QSize(235, 255); }
QSize PortfolioChartWidget::minimumSizeHint() const { return QSize(210, 220); }

void PortfolioChartWidget::applyTheme(Theme::Mode mode)
{
    m_chart->setTheme(mode == Theme::Mode::Dark ? QChart::ChartThemeDark : QChart::ChartThemeLight);
    applySliceColors();
}

void PortfolioChartWidget::applySliceColors()
{
    QColor borderColor = m_chart->backgroundBrush().color();
    if (!borderColor.isValid() || borderColor.alpha() == 0) {
        borderColor = palette().color(QPalette::Window);
    }
    const QPen borderPen(borderColor, 1.5);

    const auto slices = m_pie->slices();
    if (m_entries.isEmpty()) {
        for (QPieSlice* sl : slices) {
            sl->setColor(QColor(0x7f, 0x8c, 0x8d));
            sl->setPen(borderPen);
        }
        return;
    }

    const int count = std::min(static_cast<int>(slices.size()), static_cast<int>(m_entries.size()));
    for (int i = 0; i < count; ++i) {
        slices[i]->setColor(m_entries[i].color);
        slices[i]->setPen(borderPen);
    }
}

void PortfolioChartWidget::rebuildLegend()
{
    const int savedScroll = m_legendScroll->verticalScrollBar()->value();
    clearLayout(m_legendLay);

    if (m_entries.isEmpty()) {
        auto* emptyLbl = new QLabel("No holdings yet", m_legendScroll->widget());
        emptyLbl->setObjectName("allocationLegendEmpty");
        emptyLbl->setAlignment(Qt::AlignCenter);
        m_legendLay->addWidget(emptyLbl);
        m_legendLay->addStretch(1);
        m_legendScroll->verticalScrollBar()->setValue(0);
        return;
    }

    for (const Entry& e : m_entries) {
        auto* row = new QWidget(m_legendScroll->widget());
        row->setToolTip(QString("%1: %2% (৳ %3)")
                            .arg(e.ticker)
                            .arg(e.pct, 0, 'f', 1)
                            .arg(e.value, 0, 'f', 2));
        auto* rl = new QHBoxLayout(row);
        rl->setContentsMargins(2, 1, 2, 1);
        rl->setSpacing(6);

        auto* swatch = new QLabel(row);
        swatch->setPixmap(makeSwatchPixmap(e.color));
        swatch->setFixedSize(10, 10);
        rl->addWidget(swatch);

        auto* nameLbl = new QLabel(e.ticker, row);
        nameLbl->setObjectName("allocationLegendName");
        rl->addWidget(nameLbl);

        rl->addStretch(1);

        auto* pctLbl = new QLabel(QString("%1%").arg(e.pct, 0, 'f', 1), row);
        pctLbl->setObjectName("allocationLegendPct");
        pctLbl->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        QFont pf = pctLbl->font();
        pf.setBold(true);
        pctLbl->setFont(pf);
        rl->addWidget(pctLbl);

        m_legendLay->addWidget(row);
    }
    m_legendLay->addStretch(1);
    m_legendScroll->verticalScrollBar()->setValue(savedScroll);
}

void PortfolioChartWidget::setHoldings(const QVector<QPair<QString, double>>& slices)
{
    m_pie->clear();
    m_entries.clear();
    m_chart->setTitle("Allocation");

    QVector<QPair<QString, double>> positive;
    double total = 0.0;
    for (const auto& s : slices) {
        if (s.second > 0.0) {
            positive.push_back(s);
            total += s.second;
        }
    }

    if (total <= 0.0) {
        auto* emptySlice = m_pie->append("No Holdings", 1.0);
        emptySlice->setLabelVisible(false);
        applySliceColors();
        rebuildLegend();
        return;
    }

    std::sort(positive.begin(), positive.end(),
              [](const QPair<QString, double>& a, const QPair<QString, double>& b) {
                  if (a.second != b.second) return a.second > b.second;
                  return a.first < b.first;
              });

    m_entries.reserve(positive.size());
    for (int i = 0; i < positive.size(); ++i) {
        const QString& ticker = positive[i].first;
        const double value    = positive[i].second;
        const double pct      = (value / total) * 100.0;
        const QColor color    = kSliceColors[static_cast<std::size_t>(i) % kSliceColors.size()];
        m_entries.push_back({ticker, value, pct, color});

        auto* sl = m_pie->append(ticker, value);
        sl->setLabelVisible(false);
        connect(sl, &QPieSlice::hovered, this, [this, sl, ticker, pct, value](bool state) {
            sl->setExploded(state);
            sl->setExplodeDistanceFactor(0.07);
            if (state) {
                m_chart->setTitle(QString("%1 — %2%").arg(ticker).arg(pct, 0, 'f', 1));
                QToolTip::showText(
                    QCursor::pos(),
                    QString("%1: %2% (৳ %3)").arg(ticker).arg(pct, 0, 'f', 1).arg(value, 0, 'f', 2),
                    m_view);
            } else {
                m_chart->setTitle("Allocation");
            }
        });
    }

    applySliceColors();
    rebuildLegend();
}
