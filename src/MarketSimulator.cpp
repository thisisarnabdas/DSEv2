#include "MarketSimulator.h"
#include "Database.h"
#include "DseLiveFeed.h"
#include <QDateTime>
#include <QPair>
#include <QRandomGenerator>
#include <QTimer>
#include <gsl/gsl_fit.h>
#include <gsl/gsl_randist.h>
#include <gsl/gsl_statistics.h>
#include <algorithm>
#include <cmath>
#include <vector>

namespace {

constexpr int kInitialCandles = 30;
constexpr int kMaxCandles     = 35;
constexpr Money::Paisa kMinPricePaisa = 100; // ৳ 1.00
constexpr double kStepSigma = 0.0085;        // ~0.85% per micro-step (4 steps/candle)
constexpr int kLivePollIntervalMs = 60000;
constexpr qint64 kDetailCacheTtlMs = 5 * 60 * 1000;

Money::Paisa gbmStep(gsl_rng* rng, Money::Paisa price)
{
    const double z = gsl_ran_gaussian(rng, 1.0);
    const double factor = std::exp(-0.5 * kStepSigma * kStepSigma + kStepSigma * z);
    const Money::Paisa next = static_cast<Money::Paisa>(std::llround(static_cast<double>(price) * factor));
    return std::max<Money::Paisa>(kMinPricePaisa, next);
}

} // namespace

MarketSimulator::MarketSimulator(Database* db, QObject* parent)
    : QObject(parent), m_db(db),
      m_timer(new QTimer(this)),
      m_liveTimer(new QTimer(this)),
      m_feed(new DseLiveFeed(this)),
      m_rng(gsl_rng_alloc(gsl_rng_mt19937))
{
    gsl_rng_set(m_rng, static_cast<unsigned long>(QRandomGenerator::global()->generate64()));
    connect(m_timer, &QTimer::timeout, this, &MarketSimulator::tick);
    connect(m_liveTimer, &QTimer::timeout, this, &MarketSimulator::refreshLiveNow);
    connect(m_feed, &DseLiveFeed::quotesReady, this, &MarketSimulator::onQuotesReady);
    connect(m_feed, &DseLiveFeed::companyDetailReady, this, &MarketSimulator::onCompanyDetailReady);
    connect(m_feed, &DseLiveFeed::fetchError, this, &MarketSimulator::onFeedError);
    seedFromDatabase();
}

MarketSimulator::~MarketSimulator()
{
    if (m_rng) {
        gsl_rng_free(m_rng);
        m_rng = nullptr;
    }
}

void MarketSimulator::setStatusText(const QString& text)
{
    if (m_statusText == text) return;
    m_statusText = text;
    emit statusChanged(m_statusText);
}

void MarketSimulator::setDataSource(DataSource src)
{
    const bool changedSource = (m_source != src);
    m_source = src;

    if (m_source == DataSource::LiveDse) {
        m_timer->stop();
        m_liveTimer->start(kLivePollIntervalMs);
        refreshLiveNow();
    } else {
        m_liveTimer->stop();
        m_liveChangePct.clear();
        m_timer->start(2000);
        setStatusText(QStringLiteral("Simulated (GSL Random Walk)"));
    }

    if (changedSource) {
        emit dataSourceChanged(m_source);
    }
}

void MarketSimulator::refreshLiveNow()
{
    if (m_source != DataSource::LiveDse) return;
    m_detailFetchedMs.clear();
    setStatusText(QStringLiteral("Live DSE (fetching...)"));
    m_feed->fetchAllQuotes();
}

void MarketSimulator::requestCompanyHistory(int companyId)
{
    if (m_source != DataSource::LiveDse) return;
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const qint64 last = m_detailFetchedMs.value(companyId, 0);
    if (last > 0 && (now - last) < kDetailCacheTtlMs) return;

    const auto comp = m_db->company(companyId);
    if (!comp) return;
    m_detailFetchedMs.insert(companyId, now);
    m_feed->fetchCompanyDetail(companyId, DseLiveFeed::dseCodeForTicker(comp->ticker));
}

Candle MarketSimulator::makeCandle(Money::Paisa startPrice, qint64 candleVol)
{
    Candle c;
    c.open = std::max<Money::Paisa>(kMinPricePaisa, startPrice);
    c.high = c.open;
    c.low  = c.open;
    Money::Paisa cur = c.open;
    for (int step = 0; step < 4; ++step) {
        cur = gbmStep(m_rng, cur);
        if (cur > c.high) c.high = cur;
        if (cur < c.low)  c.low  = cur;
    }
    c.close = cur;
    c.volume = candleVol;
    return c;
}

void MarketSimulator::recomputeAnalytics(MarketSeries& s) const
{
    const int n = s.candles.size();
    if (n <= 0) return;

    std::vector<double> closes(n);
    std::vector<double> xIdx(n);
    for (int i = 0; i < n; ++i) {
        closes[i] = static_cast<double>(s.candles[i].close) / 100.0;
        xIdx[i]   = static_cast<double>(i);
    }

    const int smaCount = std::min(5, n);
    s.sma5 = gsl_stats_mean(&closes[n - smaCount], 1, static_cast<size_t>(smaCount));

    if (n >= 2) {
        std::vector<double> returnsPct;
        returnsPct.reserve(n - 1);
        for (int i = 1; i < n; ++i) {
            if (closes[i - 1] > 0.0) {
                returnsPct.push_back(((closes[i] - closes[i - 1]) / closes[i - 1]) * 100.0);
            }
        }
        s.volatilityPct = returnsPct.size() >= 2
            ? gsl_stats_sd(returnsPct.data(), 1, returnsPct.size())
            : 0.0;

        double c0 = 0.0, c1 = 0.0, cov00 = 0.0, cov01 = 0.0, cov11 = 0.0, sumsq = 0.0;
        gsl_fit_linear(xIdx.data(), 1, closes.data(), 1, static_cast<size_t>(n),
                       &c0, &c1, &cov00, &cov01, &cov11, &sumsq);
        s.trendSlope = c1;
    } else {
        s.volatilityPct = 0.0;
        s.trendSlope = 0.0;
    }

    double peak = closes[0];
    double maxDd = 0.0;
    for (double p : closes) {
        if (p > peak) peak = p;
        if (peak > 0.0) {
            const double dd = ((peak - p) / peak) * 100.0;
            if (dd > maxDd) maxDd = dd;
        }
    }
    s.maxDrawdownPct = maxDd;
}

void MarketSimulator::seedFromDatabase()
{
    m_series.clear();
    auto* rng = QRandomGenerator::global();

    for (const Company& c : m_db->companies()) {
        MarketSeries s;
        s.companyId = c.id;
        const Money::Paisa endPrice = std::max<Money::Paisa>(kMinPricePaisa, c.price);

        // Generate 30 candles backwards from endPrice so the final close matches DB price.
        QVector<Candle> rev;
        rev.reserve(kInitialCandles);
        Money::Paisa curClose = endPrice;
        for (int i = 0; i < kInitialCandles; ++i) {
            Candle cd;
            cd.close = curClose;
            Money::Paisa p = curClose;
            cd.high = p;
            cd.low  = p;
            for (int step = 0; step < 4; ++step) {
                p = gbmStep(m_rng, p);
                if (p > cd.high) cd.high = p;
                if (p < cd.low)  cd.low  = p;
            }
            cd.open = p;
            cd.volume = 400 + rng->bounded(3000);
            rev.push_back(cd);
            curClose = cd.open;
        }

        s.candles.reserve(kInitialCandles);
        s.history.reserve(kInitialCandles);
        s.volume = 0;
        for (int i = rev.size() - 1; i >= 0; --i) {
            s.candles.push_back(rev[i]);
            s.history.push_back(rev[i].close);
            s.volume += rev[i].volume;
        }

        s.openPrice = s.candles.first().open;
        s.currentPrice = s.candles.last().close;
        s.dayHigh = s.candles.first().high;
        s.dayLow  = s.candles.first().low;
        for (const Candle& cd : s.candles) {
            if (cd.high > s.dayHigh) s.dayHigh = cd.high;
            if (cd.low  < s.dayLow)  s.dayLow  = cd.low;
        }
        recomputeAnalytics(s);
        m_series.insert(c.id, s);
    }
}

void MarketSimulator::start(int intervalMs)
{
    if (m_source == DataSource::LiveDse) {
        m_liveTimer->start(kLivePollIntervalMs);
    } else {
        m_timer->start(intervalMs);
    }
}

void MarketSimulator::stop()
{
    m_timer->stop();
    m_liveTimer->stop();
}

MarketSeries MarketSimulator::series(int companyId) const { return m_series.value(companyId); }

double MarketSimulator::changePercent(int companyId) const
{
    if (m_source == DataSource::LiveDse && m_liveChangePct.contains(companyId)) {
        return m_liveChangePct.value(companyId);
    }
    const auto it = m_series.constFind(companyId);
    if (it == m_series.constEnd() || it->openPrice <= 0) return 0.0;
    return (static_cast<double>(it->currentPrice - it->openPrice) / static_cast<double>(it->openPrice)) * 100.0;
}

void MarketSimulator::onQuotesReady(const QHash<QString, LiveQuote>& quotes)
{
    if (m_source != DataSource::LiveDse) return;
    if (m_series.isEmpty()) seedFromDatabase();

    QVector<QPair<int, Money::Paisa>> updates;
    for (const Company& c : m_db->companies()) {
        const QString code = DseLiveFeed::dseCodeForTicker(c.ticker);
        const auto qIt = quotes.constFind(code);
        if (qIt == quotes.constEnd()) continue;

        const LiveQuote& q = qIt.value();
        MarketSeries& s = m_series[c.id];
        s.companyId = c.id;
        s.currentPrice = q.price;
        s.openPrice = std::max<Money::Paisa>(kMinPricePaisa, q.price - q.delta);
        m_liveChangePct.insert(c.id, q.changePct);

        if (!s.candles.isEmpty()) {
            Candle& last = s.candles.last();
            last.close = q.price;
            last.high  = std::max({last.high, last.open, q.price});
            last.low   = std::min({last.low > 0 ? last.low : q.price, last.open, q.price});
            s.history.last() = q.price;
        }
        if (q.price > s.dayHigh) s.dayHigh = q.price;
        if (s.dayLow <= 0 || q.price < s.dayLow) s.dayLow = q.price;
        recomputeAnalytics(s);
        updates.push_back({c.id, q.price});
    }

    if (!updates.isEmpty()) {
        m_db->updateCompanyPrices(updates);
        setStatusText(QString("Live DSE (updated %1)").arg(QDateTime::currentDateTime().toString("HH:mm:ss")));
        emit pricesUpdated();
    }
}

void MarketSimulator::onCompanyDetailReady(int companyId, const LiveCompanyDetail& detail)
{
    if (m_source != DataSource::LiveDse) return;
    auto it = m_series.find(companyId);
    if (it == m_series.end()) return;

    MarketSeries& s = it.value();
    if (!detail.candles.isEmpty()) {
        s.candles = detail.candles;
        s.history.clear();
        s.history.reserve(s.candles.size());
        for (const Candle& cd : s.candles) {
            s.history.push_back(cd.close);
        }
        s.hasRealHistory = true;
        if (s.currentPrice <= 0) {
            s.currentPrice = s.candles.last().close;
        }
        if (s.openPrice <= 0) {
            s.openPrice = s.candles.first().open;
        }
    }
    if (detail.dayHigh > 0) s.dayHigh = detail.dayHigh;
    if (detail.dayLow > 0)  s.dayLow  = detail.dayLow;
    if (detail.volume > 0)  s.volume  = detail.volume;
    recomputeAnalytics(s);

    if (s.currentPrice > 0) {
        m_db->updateCompanyPrices({{companyId, s.currentPrice}});
    }
    m_db->updateCompanyFundamentals(companyId, detail.marketCap, detail.peRatio, detail.dividendYield);

    if (!detail.lastUpdate.isEmpty()) {
        setStatusText(QString("Live DSE (%1)").arg(detail.lastUpdate));
    }
    emit pricesUpdated();
}

void MarketSimulator::onFeedError(const QString& message)
{
    if (m_source != DataSource::LiveDse) return;
    setStatusText(QString("Live DSE (offline — %1)").arg(message));
}

void MarketSimulator::tick()
{
    if (m_series.isEmpty()) seedFromDatabase();

    auto* rng = QRandomGenerator::global();
    QVector<QPair<int, Money::Paisa>> updates;
    updates.reserve(m_series.size());

    for (auto it = m_series.begin(); it != m_series.end(); ++it) {
        MarketSeries& s = it.value();
        const qint64 vol = 150 + rng->bounded(2800);
        const Candle cd = makeCandle(s.currentPrice, vol);
        s.currentPrice = cd.close;
        s.candles.push_back(cd);
        s.history.push_back(cd.close);
        if (s.candles.size() > kMaxCandles) s.candles.removeFirst();
        if (s.history.size() > kMaxCandles) s.history.removeFirst();
        if (cd.high > s.dayHigh) s.dayHigh = cd.high;
        if (cd.low  < s.dayLow)  s.dayLow  = cd.low;
        s.volume += vol;
        recomputeAnalytics(s);
        updates.push_back({s.companyId, cd.close});
    }

    m_db->updateCompanyPrices(updates);
    emit pricesUpdated();
}
