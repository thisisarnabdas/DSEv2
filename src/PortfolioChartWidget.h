#pragma once
#include "Theme.h"
#include <QColor>
#include <QPair>
#include <QString>
#include <QVector>
#include <QWidget>

class QChart;
class QChartView;
class QPieSeries;
class QScrollArea;
class QVBoxLayout;

class PortfolioChartWidget : public QWidget {
    Q_OBJECT
public:
    explicit PortfolioChartWidget(QWidget* parent = nullptr);

    void setHoldings(const QVector<QPair<QString, double>>& slices);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

private:
    struct Entry {
        QString ticker;
        double  value = 0.0;
        double  pct   = 0.0;
        QColor  color;
    };

    void applyTheme(Theme::Mode mode);
    void applySliceColors();
    void rebuildLegend();

    QChart*        m_chart;
    QChartView*    m_view;
    QPieSeries*    m_pie;
    QScrollArea*   m_legendScroll = nullptr;
    QVBoxLayout*   m_legendLay    = nullptr;
    QVector<Entry> m_entries;
};
