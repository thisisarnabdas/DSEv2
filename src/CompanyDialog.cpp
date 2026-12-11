#include "CompanyDialog.h"
#include "Database.h"
#include "MarketSimulator.h"
#include "Money.h"
#include "PriceChartWidget.h"
#include <QFormLayout>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QVBoxLayout>

CompanyDialog::CompanyDialog(Database* db, MarketSimulator* market,
                             int userId, int companyId, QWidget* parent)
    : QDialog(parent), m_db(db), m_market(market), m_userId(userId), m_companyId(companyId)
{
    // Qt::Dialog with a parent = Wayland xdg_toplevel with a transient parent.
    setWindowFlags(Qt::Dialog | Qt::WindowTitleHint | Qt::WindowCloseButtonHint);
    setModal(false);
    setMinimumWidth(480);

    const auto comp = m_db->company(companyId);
    m_ticker = comp ? comp->ticker : QString::number(companyId);
    setWindowTitle(comp ? QString("%1 (%2)").arg(comp->name, m_ticker) : m_ticker);

    auto* col = new QVBoxLayout(this);
    col->setContentsMargins(16, 16, 16, 16);
    col->setSpacing(10);

    // Header: logo or native ticker badge + company title + live price
    auto* hdrRow = new QHBoxLayout;
    auto* logo = new QLabel(this);
    QPixmap pm(QString(":/images/%1.png").arg(m_ticker));
    if (!pm.isNull()) {
        logo->setPixmap(pm.scaled(72, 72, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        logo->setAlignment(Qt::AlignCenter);
        hdrRow->addWidget(logo);
    } else {
        auto* badge = new QFrame(this);
        badge->setFrameShape(QFrame::StyledPanel);
        badge->setFrameShadow(QFrame::Raised);
        auto* bl = new QVBoxLayout(badge);
        bl->setContentsMargins(10, 10, 10, 10);
        auto* badgeLbl = new QLabel(m_ticker, badge);
        QFont bf = badgeLbl->font(); bf.setBold(true);
        badgeLbl->setFont(bf);
        badgeLbl->setAlignment(Qt::AlignCenter);
        bl->addWidget(badgeLbl);
        hdrRow->addWidget(badge);
    }

    auto* hdrText = new QVBoxLayout;
    m_headerInfo = new QLabel(comp ? QString("%1 (%2)").arg(comp->name, m_ticker) : m_ticker, this);
    QFont hf = m_headerInfo->font(); hf.setPointSize(13); hf.setBold(true);
    m_headerInfo->setFont(hf);
    hdrText->addWidget(m_headerInfo);

    m_price = new QLabel(this);
    QFont pf = m_price->font(); pf.setPointSize(12);
    m_price->setFont(pf);
    hdrText->addWidget(m_price);
    hdrRow->addLayout(hdrText, 1);
    col->addLayout(hdrRow);

    // Live price chart
    m_chart = new PriceChartWidget(this);
    col->addWidget(m_chart, 1);

    // Company Information group box
    auto* infoBox = new QGroupBox("Company Information", this);
    auto* form = new QFormLayout(infoBox);
    m_sector      = new QLabel("-", infoBox);
    m_marketCap   = new QLabel("-", infoBox);
    m_peRatio     = new QLabel("-", infoBox);
    m_divYield    = new QLabel("-", infoBox);
    m_dayStats    = new QLabel("-", infoBox);
    m_volume      = new QLabel("-", infoBox);
    m_volatility  = new QLabel("-", infoBox);
    m_smaTrend    = new QLabel("-", infoBox);
    m_drawdown    = new QLabel("-", infoBox);
    m_holdingInfo = new QLabel("-", infoBox);
    m_description = new QLabel("-", infoBox);
    m_description->setWordWrap(true);

    form->addRow("Sector:", m_sector);
    form->addRow("Market Cap:", m_marketCap);
    form->addRow("P/E Ratio:", m_peRatio);
    form->addRow("Dividend Yield:", m_divYield);
    form->addRow("Open / High / Low:", m_dayStats);
    form->addRow("Volume:", m_volume);
    form->addRow("Volatility (GSL σ):", m_volatility);
    form->addRow("SMA-5 / Trend (GSL):", m_smaTrend);
    form->addRow("Max Drawdown:", m_drawdown);
    form->addRow("Your Position:", m_holdingInfo);
    form->addRow("Overview:", m_description);
    col->addWidget(infoBox);

    m_approvalNotice = new QLabel(this);
    m_approvalNotice->setWordWrap(true);
    col->addWidget(m_approvalNotice);

    auto* row = new QHBoxLayout;
    m_buyBtn = new QPushButton("Buy", this);
    m_sellBtn = new QPushButton("Sell", this);
    QFont bf = m_buyBtn->font(); bf.setPointSize(14);
    m_buyBtn->setFont(bf); m_sellBtn->setFont(bf);
    m_buyBtn->setMinimumSize(120, 40); m_sellBtn->setMinimumSize(120, 40);
    row->addWidget(m_buyBtn);
    row->addWidget(m_sellBtn);
    col->addLayout(row);

    connect(m_buyBtn,  &QPushButton::clicked, this, &CompanyDialog::buy);
    connect(m_sellBtn, &QPushButton::clicked, this, &CompanyDialog::sell);
    if (m_market) {
        connect(m_market, &MarketSimulator::pricesUpdated, this, &CompanyDialog::reloadData);
        m_market->requestCompanyHistory(m_companyId);
    }

    reloadData();
    adjustSize();
    setMinimumSize(sizeHint());
}

void CompanyDialog::reloadData()
{
    const auto comp = m_db->company(m_companyId);
    const MarketSeries ser = m_market ? m_market->series(m_companyId) : MarketSeries{};
    const Money::Paisa livePrice = (ser.currentPrice > 0) ? ser.currentPrice : (comp ? comp->price : 0);
    const double pct = m_market ? m_market->changePercent(m_companyId) : 0.0;

    m_price->setText(QString("৳ %1  (%2%3%)")
                         .arg(Money::toTakaString(livePrice))
                         .arg(pct >= 0.0 ? "+" : "")
                         .arg(pct, 0, 'f', 2));

    if (comp) {
        m_chart->setSeries(QString("%1 (%2)").arg(comp->name, comp->ticker), ser);
        m_sector->setText(comp->sector);
        m_marketCap->setText(comp->marketCap);
        m_peRatio->setText(QString::number(comp->peRatio, 'f', 1));
        m_divYield->setText(QString::number(comp->dividendYield, 'f', 1) + "%");
        m_description->setText(comp->description);
    }

    m_dayStats->setText(QString("৳ %1 / ৳ %2 / ৳ %3")
                            .arg(Money::toTakaString(ser.openPrice),
                                 Money::toTakaString(ser.dayHigh),
                                 Money::toTakaString(ser.dayLow)));
    m_volume->setText(QString::number(ser.volume) + " shares");
    m_volatility->setText(QString::number(ser.volatilityPct, 'f', 2) + "%");
    m_smaTrend->setText(QString("৳ %1 (%2%3/tick)")
                            .arg(QString::number(ser.sma5, 'f', 2),
                                 ser.trendSlope >= 0.0 ? "+" : "",
                                 QString::number(ser.trendSlope, 'f', 2)));
    m_drawdown->setText(QString::number(ser.maxDrawdownPct, 'f', 2) + "%");

    const qint64 owned = m_db->sharesOwned(m_userId, m_companyId);
    m_holdingInfo->setText(QString("%1 shares (Value: ৳ %2)")
                               .arg(owned)
                               .arg(Money::toTakaString(owned * livePrice)));

    const bool approved = m_db->isUserApproved(m_userId);
    m_buyBtn->setEnabled(approved);
    m_sellBtn->setEnabled(approved);
    if (approved) {
        m_approvalNotice->setVisible(false);
    } else {
        m_approvalNotice->setText("Transactions disabled until admin approves your account.");
        m_approvalNotice->setVisible(true);
    }
}

void CompanyDialog::buy()
{
    bool ok = false;
    const int qty = QInputDialog::getInt(this, m_ticker, "Enter Number of Shares To Buy",
                                         1, 1, 1'000'000'000, 1, &ok);
    if (!ok) return;

    QString err;
    switch (m_db->buy(m_userId, m_companyId, qty, &err)) {
    case Database::TradeResult::Ok:
        QMessageBox::information(this, "Done", m_ticker + " Shares Bought Successfully");
        reloadData();
        emit traded();
        break;
    case Database::TradeResult::InsufficientFunds:
        QMessageBox::critical(this, "Error", "Insufficient balance to make the purchase.");
        break;
    case Database::TradeResult::AccountNotApproved:
        QMessageBox::warning(this, "Account Under Review",
                             err.isEmpty() ? "Account is not approved for trading." : err);
        reloadData();
        break;
    default:
        QMessageBox::critical(this, "Error", err.isEmpty() ? "Purchase failed." : err);
    }
}

void CompanyDialog::sell()
{
    bool ok = false;
    const int qty = QInputDialog::getInt(this, m_ticker, "Enter Number of Shares To Sell",
                                         1, 1, 1'000'000'000, 1, &ok);
    if (!ok) return;

    QString err;
    switch (m_db->sell(m_userId, m_companyId, qty, &err)) {
    case Database::TradeResult::Ok:
        QMessageBox::information(this, "Done",
            QString("You have sold %1 shares of %2.").arg(qty).arg(m_ticker));
        reloadData();
        emit traded();
        break;
    case Database::TradeResult::InsufficientShares:
        QMessageBox::critical(this, "Error", "You do not have enough shares to make the sale.");
        break;
    case Database::TradeResult::AccountNotApproved:
        QMessageBox::warning(this, "Account Under Review",
                             err.isEmpty() ? "Account is not approved for trading." : err);
        reloadData();
        break;
    default:
        QMessageBox::critical(this, "Error", err.isEmpty() ? "Sale failed." : err);
    }
}
