#include "DashboardPage.h"
#include "AddFundsDialog.h"
#include "CompanyDialog.h"
#include "Database.h"
#include "MarketSimulator.h"
#include "Money.h"
#include "PriceChartWidget.h"
#include "PortfolioChartWidget.h"
#include <QAbstractItemView>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QTableWidget>
#include <QVBoxLayout>

static void clearLayout(QLayout* lay)
{
    while (QLayoutItem* it = lay->takeAt(0)) {
        if (auto* w = it->widget()) w->deleteLater();
        if (auto* l = it->layout()) clearLayout(l);
        delete it;
    }
}

DashboardPage::DashboardPage(Database* db, MarketSimulator* market, QWidget* parent)
    : QWidget(parent), m_db(db), m_market(market)
{
    auto* grid = new QGridLayout(this);
    grid->setContentsMargins(10, 10, 10, 10);
    grid->setSpacing(10);
    grid->setColumnStretch(0, 0);
    grid->setColumnStretch(1, 1);
    grid->setRowStretch(2, 1);

    // --- Account Status Banner (row 0, cols 0-1)
    auto* statusFrame = new QFrame(this);
    statusFrame->setFrameShape(QFrame::StyledPanel);
    statusFrame->setFrameShadow(QFrame::Raised);
    auto* statusLay = new QHBoxLayout(statusFrame);
    statusLay->setContentsMargins(10, 6, 10, 6);
    m_statusBanner = new QLabel("Account Status: -", statusFrame);
    m_statusBanner->setObjectName("accountStatusBanner");
    QFont sf = m_statusBanner->font();
    sf.setBold(true);
    m_statusBanner->setFont(sf);
    statusLay->addWidget(m_statusBanner);
    statusLay->addStretch(1);
    m_feedStatus = new QLabel(m_market ? m_market->feedStatusText() : QString(), statusFrame);
    m_feedStatus->setObjectName("feedStatusLabel");
    statusLay->addWidget(m_feedStatus);
    grid->addWidget(statusFrame, 0, 0, 1, 2);

    // --- Wallet card (row 1, col 0)
    auto* wallet = new QFrame(this);
    wallet->setFrameShape(QFrame::StyledPanel);
    wallet->setFrameShadow(QFrame::Raised);
    auto* wl = new QHBoxLayout(wallet);
    wl->setContentsMargins(8, 6, 8, 6);
    wl->addWidget(new QLabel("Balance: ৳", wallet));
    m_balance = new QLabel("0", wallet);
    QFont f = m_balance->font(); f.setPointSize(11); f.setBold(true);
    m_balance->setFont(f);
    wl->addWidget(m_balance);
    wl->addStretch(1);
    m_addBtn = new QPushButton("Add +", wallet);
    m_addBtn->setObjectName("addFundsButton");
    wl->addWidget(m_addBtn);
    grid->addWidget(wallet, 1, 0);

    // --- Portfolio card (row 2, col 0)
    auto* port = new QFrame(this);
    port->setFrameShape(QFrame::StyledPanel);
    port->setFrameShadow(QFrame::Raised);
    port->setMinimumWidth(250);
    auto* pl = new QVBoxLayout(port);
    pl->setContentsMargins(8, 8, 8, 8);
    auto* portTitle = new QLabel("Portfolio", port);
    QFont h = portTitle->font(); h.setPointSize(16);
    portTitle->setFont(h);
    portTitle->setAlignment(Qt::AlignCenter);
    pl->addWidget(portTitle);

    auto* holdScroll = new QScrollArea(port);
    holdScroll->setWidgetResizable(true);
    holdScroll->setFrameShape(QFrame::NoFrame);
    auto* holdInner = new QWidget(holdScroll);
    m_holdingsLay = new QVBoxLayout(holdInner);
    m_holdingsLay->setContentsMargins(0, 0, 0, 0);
    m_holdingsLay->addStretch(1);
    holdScroll->setWidget(holdInner);
    pl->addWidget(holdScroll, 1);

    m_portChart = new PortfolioChartWidget(port);
    pl->addWidget(m_portChart);

    auto* logoutBtn = new QPushButton("Logout", port);
    pl->addWidget(logoutBtn, 0, Qt::AlignHCenter);
    grid->addWidget(port, 2, 0);

    // --- Watchlist + Chart card (rows 1-2, col 1)
    auto* watch = new QFrame(this);
    watch->setFrameShape(QFrame::StyledPanel);
    watch->setFrameShadow(QFrame::Raised);
    auto* sl = new QVBoxLayout(watch);
    sl->setContentsMargins(8, 8, 8, 8);
    sl->setSpacing(8);

    auto* watchTitle = new QLabel("Market Watchlist & Live Price Chart", watch);
    watchTitle->setFont(h);
    watchTitle->setAlignment(Qt::AlignCenter);
    sl->addWidget(watchTitle);

    m_watchTable = new QTableWidget(0, 6, watch);
    m_watchTable->setObjectName("watchlistTable");
    m_watchTable->setHorizontalHeaderLabels(
        {"Ticker", "Company", "Sector", "Price (৳)", "Change", "Action"});
    m_watchTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_watchTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_watchTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_watchTable->verticalHeader()->setVisible(false);
    m_watchTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_watchTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    sl->addWidget(m_watchTable, 1);

    m_chart = new PriceChartWidget(watch);
    sl->addWidget(m_chart, 1);

    m_companyQuickInfo = new QLabel("Select a company to view live price chart and details.", watch);
    m_companyQuickInfo->setWordWrap(true);
    sl->addWidget(m_companyQuickInfo);

    grid->addWidget(watch, 1, 1, 2, 1);

    connect(m_addBtn,  &QPushButton::clicked, this, &DashboardPage::addFunds);
    connect(logoutBtn, &QPushButton::clicked, this, &DashboardPage::logout);
    connect(m_watchTable, &QTableWidget::itemSelectionChanged,
            this, &DashboardPage::updateSelectedChart);
    connect(m_watchTable, &QTableWidget::cellDoubleClicked, this, [this](int row, int) {
        if (auto* it = m_watchTable->item(row, 0)) {
            openCompany(it->data(Qt::UserRole).toInt());
        }
    });
    if (m_market) {
        connect(m_market, &MarketSimulator::pricesUpdated,
                this, &DashboardPage::updateLivePrices);
        connect(m_market, &MarketSimulator::statusChanged,
                m_feedStatus, &QLabel::setText);
    }
    connect(&Theme::instance(), &Theme::changed, this, &DashboardPage::onThemeChanged);
}

void DashboardPage::setUser(int userId)
{
    m_userId = userId;
    refresh();
}

void DashboardPage::refresh()
{
    if (m_userId < 0) return;

    const QString status = m_db->userStatus(m_userId);
    const bool approved = (status.compare("approved", Qt::CaseInsensitive) == 0);
    if (Database::isDemoUser(m_userId)) {
        m_statusBanner->setText("Demo Sandbox Mode — Approved showcase account (isolated; changes do not affect real data)");
    } else if (approved) {
        m_statusBanner->setText("Account Status: Approved (Trading & wallet deposits enabled)");
    } else if (status.compare("rejected", Qt::CaseInsensitive) == 0) {
        m_statusBanner->setText("Account Status: Rejected — transactions are disabled.");
    } else {
        m_statusBanner->setText("Account Status: Pending Admin Review — transactions disabled until approved.");
    }
    m_addBtn->setEnabled(approved);

    const auto bal = m_db->walletBalance(m_userId);
    m_balance->setText(bal ? Money::toCompact(*bal) : "?");
    m_balance->setToolTip(bal ? "৳ " + Money::toTakaString(*bal) : QString());

    // Holdings
    clearLayout(m_holdingsLay);
    m_bagIcons.clear();
    const bool dark = Theme::instance().mode() == Theme::Mode::Dark;
    for (const Holding& hld : m_db->holdings(m_userId)) {
        auto* row = new QWidget;
        auto* rl = new QHBoxLayout(row);
        rl->setContentsMargins(4, 4, 4, 4);
        auto* bag = new QLabel(row);
        bag->setPixmap(QPixmap(dark ? ":/images/bagw.png" : ":/images/bagb.png")
                           .scaled(20, 15, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
        m_bagIcons.push_back(bag);
        rl->addWidget(bag);
        rl->addWidget(new QLabel(QString("%1 : %2 shares").arg(hld.ticker).arg(hld.shares), row));
        rl->addStretch(1);
        m_holdingsLay->addWidget(row);
    }
    m_holdingsLay->addStretch(1);

    // Watchlist table
    const int prevSelectedId = selectedCompanyId();
    const auto comps = m_db->companies();
    m_watchTable->setRowCount(comps.size());
    int rowToSelect = 0;

    for (int r = 0; r < comps.size(); ++r) {
        const Company& c = comps[r];
        if (c.id == prevSelectedId) rowToSelect = r;

        auto* tickerItem = new QTableWidgetItem(c.ticker);
        tickerItem->setData(Qt::UserRole, c.id);
        m_watchTable->setItem(r, 0, tickerItem);
        m_watchTable->setItem(r, 1, new QTableWidgetItem(c.name));
        m_watchTable->setItem(r, 2, new QTableWidgetItem(c.sector));
        m_watchTable->setItem(r, 3, new QTableWidgetItem);
        m_watchTable->setItem(r, 4, new QTableWidgetItem);

        auto* viewBtn = new QPushButton("View", m_watchTable);
        const int id = c.id;
        connect(viewBtn, &QPushButton::clicked, this, [this, id] { openCompany(id); });
        m_watchTable->setCellWidget(r, 5, viewBtn);
    }

    if (!comps.isEmpty()) {
        m_watchTable->selectRow(rowToSelect);
    }
    updateLivePrices();
    updatePortfolioChart();
}

int DashboardPage::selectedCompanyId() const
{
    const int row = m_watchTable->currentRow();
    if (row < 0) return -1;
    const auto* item = m_watchTable->item(row, 0);
    return item ? item->data(Qt::UserRole).toInt() : -1;
}

void DashboardPage::updateLivePrices()
{
    const auto comps = m_db->companies();
    if (m_watchTable->rowCount() != comps.size()) return;

    for (int r = 0; r < comps.size(); ++r) {
        const Company& c = comps[r];
        const MarketSeries ser = m_market ? m_market->series(c.id) : MarketSeries{};
        const Money::Paisa price = (ser.currentPrice > 0) ? ser.currentPrice : c.price;
        const double pct = m_market ? m_market->changePercent(c.id) : 0.0;

        if (auto* priceItem = m_watchTable->item(r, 3)) {
            priceItem->setText(Money::toTakaString(price));
        }
        if (auto* chgItem = m_watchTable->item(r, 4)) {
            chgItem->setText(QString("%1%2%").arg(pct >= 0.0 ? "+" : "").arg(pct, 0, 'f', 2));
            chgItem->setForeground(pct >= 0.0 ? QColor(0x27, 0xae, 0x60) : QColor(0xe7, 0x4c, 0x3c));
        }
    }
    updateSelectedChart();
    updatePortfolioChart();
}

void DashboardPage::updatePortfolioChart()
{
    if (m_userId < 0) return;
    QVector<QPair<QString, double>> slices;
    for (const Holding& hld : m_db->holdings(m_userId)) {
        const MarketSeries ser = m_market ? m_market->series(hld.companyId) : MarketSeries{};
        Money::Paisa livePrice = ser.currentPrice;
        if (livePrice <= 0) {
            const auto comp = m_db->company(hld.companyId);
            livePrice = comp ? comp->price : 0;
        }
        const double valueTaka = static_cast<double>(hld.shares * livePrice) / 100.0;
        if (valueTaka > 0.0) {
            slices.push_back({hld.ticker, valueTaka});
        }
    }
    m_portChart->setHoldings(slices);
}

void DashboardPage::updateSelectedChart()
{
    int cid = selectedCompanyId();
    if (cid < 0 && m_watchTable->rowCount() > 0) {
        if (auto* it = m_watchTable->item(0, 0)) cid = it->data(Qt::UserRole).toInt();
    }
    if (cid < 0) return;

    const auto comp = m_db->company(cid);
    if (!comp) return;

    const MarketSeries ser = m_market ? m_market->series(cid) : MarketSeries{};
    m_chart->setSeries(QString("%1 (%2)").arg(comp->name, comp->ticker), ser);
    if (m_market) {
        m_market->requestCompanyHistory(cid);
    }

    m_companyQuickInfo->setText(
        QString("Sector: %1 | Cap: %2 | P/E: %3 | Div: %4% | High: ৳ %5 | Low: ৳ %6 | Vol: %7\n"
                "GSL Analytics — σ: %8% | SMA-5: ৳ %9 | Trend: %10%11/tick | Max DD: %12%")
            .arg(comp->sector,
                 comp->marketCap,
                 QString::number(comp->peRatio, 'f', 1),
                 QString::number(comp->dividendYield, 'f', 1),
                 Money::toTakaString(ser.dayHigh),
                 Money::toTakaString(ser.dayLow),
                 QString::number(ser.volume),
                 QString::number(ser.volatilityPct, 'f', 2),
                 QString::number(ser.sma5, 'f', 2),
                 ser.trendSlope >= 0.0 ? "+" : "",
                 QString::number(ser.trendSlope, 'f', 2),
                 QString::number(ser.maxDrawdownPct, 'f', 2)));
}

void DashboardPage::onThemeChanged(Theme::Mode m)
{
    const bool dark = m == Theme::Mode::Dark;
    for (QLabel* bag : m_bagIcons) if (bag)
        bag->setPixmap(QPixmap(dark ? ":/images/bagw.png" : ":/images/bagb.png")
                           .scaled(20, 15, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
    m_chart->update();
}

void DashboardPage::addFunds()
{
    if (!m_db->isUserApproved(m_userId)) {
        QMessageBox::warning(this, "Account Under Review",
            "Your account is pending admin approval. You cannot add funds until approved.");
        return;
    }

    AddFundsDialog dlg(this);
    if (dlg.exec() != QDialog::Accepted) return;

    QString err;
    if (!m_db->addFunds(m_userId, dlg.amount(), &err)) {
        QMessageBox::critical(this, "Error",
            err.isEmpty() ? "User wallet not found. Please check the user ID." : err);
        return;
    }
    const auto nb = m_db->walletBalance(m_userId).value_or(0);
    QMessageBox::information(this, "Success",
        QString("Added ৳%1 via %2.\nNew balance: ৳%3")
            .arg(Money::toTakaString(dlg.amount()), dlg.maskedCard(), Money::toTakaString(nb)));
    refresh();
}

void DashboardPage::openCompany(int companyId)
{
    // Replace any existing popup, mirroring `top.destroy()` in the original.
    if (m_dialog) m_dialog->close();

    m_dialog = new CompanyDialog(m_db, m_market, m_userId, companyId, window());
    m_dialog->setAttribute(Qt::WA_DeleteOnClose);
    connect(m_dialog, &CompanyDialog::traded, this, &DashboardPage::refresh);
    m_dialog->show();   // non-modal, like CTkToplevel
}

void DashboardPage::logout()
{
    if (m_dialog) m_dialog->close();
    m_userId = -1;
    emit logoutRequested();
}
