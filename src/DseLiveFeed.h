#pragma once
#include "MarketSimulator.h"
#include "Money.h"
#include <QByteArray>
#include <QHash>
#include <QObject>
#include <QSet>
#include <QString>
#include <QVector>
#include <optional>

class QNetworkAccessManager;

struct LiveQuote {
    QString      dseCode;
    Money::Paisa price = 0;
    double       changePct = 0.0;
    Money::Paisa delta = 0;
};

struct LiveCompanyDetail {
    QString         dseCode;
    Money::Paisa    dayHigh = 0;
    Money::Paisa    dayLow = 0;
    qint64          volume = 0;
    QString         marketCap;
    double          peRatio = 0.0;
    double          dividendYield = 0.0;
    QString         lastUpdate;
    QVector<Candle> candles;
};

class DseLiveFeed : public QObject {
    Q_OBJECT
public:
    explicit DseLiveFeed(QObject* parent = nullptr);

    void fetchAllQuotes();
    void fetchCompanyDetail(int companyId, const QString& dseCode);

    static QString dseCodeForTicker(const QString& ticker);
    static QHash<QString, LiveQuote> parseTickerQuotes(const QByteArray& body);
    static std::optional<LiveCompanyDetail> parseCompanyDetail(const QString& dseCode, const QByteArray& body);

signals:
    void quotesReady(const QHash<QString, LiveQuote>& quotes);
    void companyDetailReady(int companyId, const LiveCompanyDetail& detail);
    void fetchError(const QString& message);

private:
    QNetworkAccessManager* m_nam;
    bool                   m_quotesInFlight = false;
    QSet<int>              m_detailInFlight;
};
