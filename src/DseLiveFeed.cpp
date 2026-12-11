#include "DseLiveFeed.h"
#include <QMap>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QUrl>
#include <algorithm>
#include <cmath>

namespace {

QString normalizedText(const QByteArray& body)
{
    QString s = QString::fromUtf8(body);
    s.replace(QStringLiteral("\\\""), QStringLiteral("\""));
    return s;
}

Money::Paisa doubleToPaisa(double val)
{
    return static_cast<Money::Paisa>(std::llround(val * 100.0));
}

QString formatMarketCap(double bdt)
{
    if (bdt >= 1'000'000'000.0) {
        return QString("BDT %1B").arg(bdt / 1'000'000'000.0, 0, 'f', 1);
    }
    if (bdt >= 1'000'000.0) {
        return QString("BDT %1M").arg(bdt / 1'000'000.0, 0, 'f', 1);
    }
    return QString();
}

} // namespace

DseLiveFeed::DseLiveFeed(QObject* parent)
    : QObject(parent), m_nam(new QNetworkAccessManager(this))
{
}

QString DseLiveFeed::dseCodeForTicker(const QString& ticker)
{
    static const QHash<QString, QString> map = {
        {"WALTON",      "WALTONHIL"},
        {"DBBL",        "DUTCHBANGL"},
        {"LANKABANGLA", "LANKABAFIN"}
    };
    const QString key = ticker.trimmed().toUpper();
    return map.value(key, key);
}

QHash<QString, LiveQuote> DseLiveFeed::parseTickerQuotes(const QByteArray& body)
{
    QHash<QString, LiveQuote> out;
    const QString text = normalizedText(body);

    static const QRegularExpression re(
        R"re(\{"code":"([A-Za-z0-9]+)","price":"([0-9,]+(?:\.[0-9]+)?)","change":(-?[0-9]+(?:\.[0-9]+)?),"delta":(-?[0-9]+(?:\.[0-9]+)?)\})re");

    auto it = re.globalMatch(text);
    while (it.hasNext()) {
        const auto m = it.next();
        QString priceStr = m.captured(2);
        priceStr.remove(QLatin1Char(','));
        const auto pricePaisa = Money::parseTaka(priceStr);
        if (!pricePaisa || *pricePaisa <= 0) continue;

        LiveQuote q;
        q.dseCode   = m.captured(1).toUpper();
        q.price     = *pricePaisa;
        q.changePct = m.captured(3).toDouble();
        q.delta     = doubleToPaisa(m.captured(4).toDouble());
        out.insert(q.dseCode, q);
    }
    return out;
}

std::optional<LiveCompanyDetail> DseLiveFeed::parseCompanyDetail(const QString& dseCode, const QByteArray& body)
{
    const QString text = normalizedText(body);
    LiveCompanyDetail d;
    d.dseCode = dseCode.toUpper();

    static const QRegularExpression summaryRe(
        R"re("high":([0-9]+(?:\.[0-9]+)?),"low":([0-9]+(?:\.[0-9]+)?),"volume":([0-9]+))re");
    if (const auto sm = summaryRe.match(text); sm.hasMatch()) {
        d.dayHigh = doubleToPaisa(sm.captured(1).toDouble());
        d.dayLow  = doubleToPaisa(sm.captured(2).toDouble());
        d.volume  = sm.captured(3).toLongLong();
    }

    static const QRegularExpression mcapRe(R"re("marketCap":([0-9]+(?:\.[0-9]+)?))re");
    if (const auto mm = mcapRe.match(text); mm.hasMatch()) {
        d.marketCap = formatMarketCap(mm.captured(1).toDouble());
    }

    static const QRegularExpression peRe(R"re("pe":([0-9]+(?:\.[0-9]+)?))re");
    if (const auto pm = peRe.match(text); pm.hasMatch()) {
        d.peRatio = pm.captured(1).toDouble();
    }

    static const QRegularExpression divRe(R"re("dividendYield":([0-9]+(?:\.[0-9]+)?))re");
    if (const auto dm = divRe.match(text); dm.hasMatch()) {
        d.dividendYield = dm.captured(1).toDouble();
    }

    static const QRegularExpression updRe(R"re("marketLastUpdate":"([^"]+)")re");
    if (const auto um = updRe.match(text); um.hasMatch()) {
        d.lastUpdate = um.captured(1).trimmed();
    }

    static const QRegularExpression candleRe(
        R"re("date":"(\d{4}-\d{2}-\d{2})","price":([0-9]+(?:\.[0-9]+)?),"open":([0-9]+(?:\.[0-9]+)?),"high":([0-9]+(?:\.[0-9]+)?),"low":([0-9]+(?:\.[0-9]+)?),"trades":[0-9]+,"volume":([0-9]+))re");

    QMap<QString, Candle> byDate;
    auto cit = candleRe.globalMatch(text);
    while (cit.hasNext()) {
        const auto m = cit.next();
        Candle cd;
        cd.close  = doubleToPaisa(m.captured(2).toDouble());
        cd.open   = doubleToPaisa(m.captured(3).toDouble());
        cd.high   = doubleToPaisa(m.captured(4).toDouble());
        cd.low    = doubleToPaisa(m.captured(5).toDouble());
        cd.volume = m.captured(6).toLongLong();
        if (cd.close <= 0 || cd.open <= 0) continue;
        cd.high = std::max({cd.high, cd.open, cd.close});
        cd.low  = std::min({cd.low > 0 ? cd.low : cd.open, cd.open, cd.close});
        byDate.insert(m.captured(1), cd);
    }

    constexpr int kMaxCandles = 35;
    QVector<Candle> ordered;
    ordered.reserve(byDate.size());
    for (auto it = byDate.cbegin(); it != byDate.cend(); ++it) {
        ordered.push_back(it.value());
    }
    if (ordered.size() > kMaxCandles) {
        ordered = ordered.mid(ordered.size() - kMaxCandles);
    }
    d.candles = std::move(ordered);

    if (d.candles.isEmpty() && d.dayHigh <= 0 && d.volume <= 0 && d.marketCap.isEmpty()) {
        return std::nullopt;
    }
    return d;
}

void DseLiveFeed::fetchAllQuotes()
{
    if (m_quotesInFlight) return;
    m_quotesInFlight = true;

    QNetworkRequest req(QUrl(QStringLiteral("https://www.dsebd.org/markets/latest-share-price?sort=code")));
    req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("DSEv2/2.0"));
    req.setTransferTimeout(12000);

    QNetworkReply* reply = m_nam->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        m_quotesInFlight = false;
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit fetchError(reply->errorString());
            return;
        }
        const auto quotes = parseTickerQuotes(reply->readAll());
        if (quotes.isEmpty()) {
            emit fetchError(QStringLiteral("No live DSE quotes found in response"));
            return;
        }
        emit quotesReady(quotes);
    });
}

void DseLiveFeed::fetchCompanyDetail(int companyId, const QString& dseCode)
{
    if (m_detailInFlight.contains(companyId)) return;
    m_detailInFlight.insert(companyId);

    const QString code = dseCode.trimmed().toUpper();
    QNetworkRequest req(QUrl(QStringLiteral("https://www.dsebd.org/company/%1").arg(code)));
    req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("DSEv2/2.0"));
    req.setTransferTimeout(12000);

    QNetworkReply* reply = m_nam->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, companyId, code] {
        m_detailInFlight.remove(companyId);
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit fetchError(reply->errorString());
            return;
        }
        const auto detail = parseCompanyDetail(code, reply->readAll());
        if (!detail) {
            emit fetchError(QStringLiteral("Could not parse DSE detail for %1").arg(code));
            return;
        }
        emit companyDetailReady(companyId, *detail);
    });
}
