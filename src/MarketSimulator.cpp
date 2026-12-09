#include "MarketSimulator.h"
#include "Database.h"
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

Money::Paisa gbmStep(gsl_rng* rng, Money::Paisa price)
{
    const double z = gsl_ran_gaussian(rng, 1.0);
    const double factor = std::exp(-0.5 * kStepSigma * kStepSigma + kStepSigma * z);
    const Money::Paisa next = static_cast<Money::Paisa>(std::llround(static_cast<double>(price) * factor));
    return std::max<Money::Paisa>(kMinPricePaisa, next);
}

} // namespace

MarketSimulator::MarketSimulator(Database* db, QObject* parent)
    : QObject(parent), m_db(db), m_timer(new QTimer(this)),
      m_rng(gsl_rng_alloc(gsl_rng_mt19937))
{
    gsl_rng_set(m_rng, static_cast<unsigned long>(QRandomGenerator::global()->generate64()));
    connect(m_timer, &QTimer::timeout, this, &MarketSimulator::tick);
    seedFromDatabase();
}

MarketSimulator::~MarketSimulator()
{
    if (m_rng) {
        gsl_rng_free(m_rng);
        m_rng = nullptr;
    }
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

void MarketSimulator::start(int intervalMs) { m_timer->start(intervalMs); }
void MarketSimulator::stop()  { m_timer->stop(); }

MarketSeries MarketSimulator::series(int companyId) const { return m_series.value(companyId); }

double MarketSimulator::changePercent(int companyId) const
{
    const auto it = m_series.constFind(companyId);
    if (it == m_series.constEnd() || it->openPrice <= 0) return 0.0;
    return (static_cast<double>(it->currentPrice - it->openPrice) / static_cast<double>(it->openPrice)) * 100.0;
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
