#pragma once
#include "Money.h"
#include <QHash>
#include <QObject>
#include <QString>
#include <QVector>
#include <gsl/gsl_rng.h>

class Database;
class DseLiveFeed;
class QTimer;
struct LiveQuote;
struct LiveCompanyDetail;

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
    bool                  hasRealHistory = false;
};

class MarketSimulator : public QObject {
    Q_OBJECT
public:
    enum class DataSource { LiveDse, Simulated };

    explicit MarketSimulator(Database* db, QObject* parent = nullptr);
    ~MarketSimulator() override;

    DataSource dataSource() const { return m_source; }
    void setDataSource(DataSource src);

    void start(int intervalMs = 2000);
    void stop();
    void refreshLiveNow();
    void requestCompanyHistory(int companyId);

    QString feedStatusText() const { return m_statusText; }
    MarketSeries series(int companyId) const;
    double changePercent(int companyId) const;

public slots:
    void tick();

signals:
    void pricesUpdated();
    void dataSourceChanged(DataSource src);
    void statusChanged(const QString& status);

private:
    void seedFromDatabase();
    Candle makeCandle(Money::Paisa startPrice, qint64 candleVol);
    void recomputeAnalytics(MarketSeries& s) const;
    void onQuotesReady(const QHash<QString, LiveQuote>& quotes);
    void onCompanyDetailReady(int companyId, const LiveCompanyDetail& detail);
    void onFeedError(const QString& message);
    void setStatusText(const QString& text);

    Database*                m_db;
    QTimer*                  m_timer;
    QTimer*                  m_liveTimer;
    DseLiveFeed*             m_feed;
    gsl_rng*                 m_rng;
    DataSource               m_source = DataSource::Simulated;
    QString                  m_statusText = QStringLiteral("Simulated (GSL Random Walk)");
    QHash<int, MarketSeries> m_series;
    QHash<int, double>       m_liveChangePct;
    QHash<int, qint64>       m_detailFetchedMs;
};
