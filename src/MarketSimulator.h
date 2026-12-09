#pragma once
#include "Money.h"
#include <QHash>
#include <QObject>
#include <QVector>
#include <gsl/gsl_rng.h>

class Database;
class QTimer;

struct Candle {
    Money::Paisa open = 0;
    Money::Paisa high = 0;
    Money::Paisa low = 0;
    Money::Paisa close = 0;
    qint64       volume = 0;
};

struct MarketSeries {
    int                   companyId = 0;
    Money::Paisa          openPrice = 0;
    Money::Paisa          currentPrice = 0;
    Money::Paisa          dayHigh = 0;
    Money::Paisa          dayLow = 0;
    qint64                volume = 0;
    QVector<Money::Paisa> history;
    QVector<Candle>       candles;
    double                volatilityPct = 0.0;
    double                sma5 = 0.0;
    double                trendSlope = 0.0;
    double                maxDrawdownPct = 0.0;
};

class MarketSimulator : public QObject {
    Q_OBJECT
public:
    explicit MarketSimulator(Database* db, QObject* parent = nullptr);
    ~MarketSimulator() override;

    void start(int intervalMs = 2000);
    void stop();

    MarketSeries series(int companyId) const;
    double changePercent(int companyId) const;

public slots:
    void tick();

signals:
    void pricesUpdated();

private:
    void seedFromDatabase();
    Candle makeCandle(Money::Paisa startPrice, qint64 candleVol);
    void recomputeAnalytics(MarketSeries& s) const;

    Database*                m_db;
    QTimer*                  m_timer;
    gsl_rng*                 m_rng;
    QHash<int, MarketSeries> m_series;
};
