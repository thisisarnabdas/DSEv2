#include "AdminPage.h"
#include "Database.h"
#include "MarketBarChartWidget.h"
#include "MarketSimulator.h"
#include "Money.h"
#include <QAbstractItemView>
#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>

AdminPage::AdminPage(Database* db, MarketSimulator* market, QWidget* parent)
    : QWidget(parent), m_db(db), m_market(market)
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(10, 10, 10, 10);
    root->setSpacing(8);

    // Header bar
    auto* topBar = new QHBoxLayout;
    auto* title = new QLabel("Admin Review Panel", this);
    QFont tf = title->font();
    tf.setPointSize(16);
    tf.setBold(true);
    title->setFont(tf);
    topBar->addWidget(title);

    m_countsLabel = new QLabel(this);
    topBar->addSpacing(12);
    topBar->addWidget(m_countsLabel);
    topBar->addStretch(1);

    m_feedStatus = new QLabel(m_market ? m_market->feedStatusText() : QString(), this);
    topBar->addWidget(m_feedStatus);
    topBar->addSpacing(8);

    auto* refreshBtn = new QPushButton("Refresh", this);
    auto* logoutBtn = new QPushButton("Logout", this);
    topBar->addWidget(refreshBtn);
    topBar->addWidget(logoutBtn);
    root->addLayout(topBar);

    auto* tabs = new QTabWidget(this);
    root->addWidget(tabs, 1);

    // --- Tab 1: User Applications ---
    auto* usersTab = new QWidget(tabs);
    auto* usersLay = new QVBoxLayout(usersTab);

    auto* filterRow = new QHBoxLayout;
    filterRow->addWidget(new QLabel("Filter Status:", usersTab));
    m_filterCombo = new QComboBox(usersTab);
    m_filterCombo->addItem("Pending",  "pending");
    m_filterCombo->addItem("Approved", "approved");
    m_filterCombo->addItem("Rejected", "rejected");
    m_filterCombo->addItem("All",      "");
    filterRow->addWidget(m_filterCombo);
    filterRow->addStretch(1);
    usersLay->addLayout(filterRow);

    m_usersTable = new QTableWidget(0, 7, usersTab);
    m_usersTable->setObjectName("adminUsersTable");
    m_usersTable->setHorizontalHeaderLabels(
        {"ID", "Full Name", "NID", "Phone", "Balance (৳)", "Card", "Status"});
    m_usersTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_usersTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_usersTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_usersTable->verticalHeader()->setVisible(false);
    m_usersTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_usersTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    usersLay->addWidget(m_usersTable, 1);

    auto* detailsBox = new QGroupBox("Application Details", usersTab);
    auto* detailsLay = new QHBoxLayout(detailsBox);
    auto* form = new QFormLayout;
    m_detId      = new QLabel("-", detailsBox);
    m_detName    = new QLabel("-", detailsBox);
    m_detNid     = new QLabel("-", detailsBox);
    m_detPhone   = new QLabel("-", detailsBox);
    m_detBalance = new QLabel("-", detailsBox);
    m_detCard    = new QLabel("-", detailsBox);
    m_detStatus  = new QLabel("-", detailsBox);
    form->addRow("User ID:", m_detId);
    form->addRow("Full Name:", m_detName);
    form->addRow("NID Number:", m_detNid);
    form->addRow("Phone:", m_detPhone);
    form->addRow("Initial Balance:", m_detBalance);
    form->addRow("Credit Card:", m_detCard);
    form->addRow("Status:", m_detStatus);
    detailsLay->addLayout(form, 1);

    auto* btnCol = new QVBoxLayout;
    m_approveBtn = new QPushButton("Approve Application", detailsBox);
    m_approveBtn->setObjectName("adminApproveButton");
    m_rejectBtn = new QPushButton("Reject Application", detailsBox);
    m_rejectBtn->setObjectName("adminRejectButton");
    btnCol->addWidget(m_approveBtn);
    btnCol->addWidget(m_rejectBtn);
    btnCol->addStretch(1);
    detailsLay->addLayout(btnCol);

    usersLay->addWidget(detailsBox);
    tabs->addTab(usersTab, "User Applications");

    // --- Tab 2: Companies & Live Market ---
    auto* compTab = new QWidget(tabs);
    auto* compLay = new QVBoxLayout(compTab);
    m_compTable = new QTableWidget(0, 9, compTab);
    m_compTable->setObjectName("adminCompaniesTable");
    m_compTable->setHorizontalHeaderLabels(
        {"Ticker", "Company", "Sector", "Live Price (৳)", "Change", "Market Cap", "P/E", "Div Yield", "Volume"});
    m_compTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_compTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_compTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_compTable->verticalHeader()->setVisible(false);
    m_compTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_compTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    compLay->addWidget(m_compTable, 1);
    m_barChart = new MarketBarChartWidget(compTab);
    compLay->addWidget(m_barChart, 1);
    tabs->addTab(compTab, "Companies & Live Market");

    connect(refreshBtn, &QPushButton::clicked, this, &AdminPage::refresh);
    connect(logoutBtn, &QPushButton::clicked, this, &AdminPage::logoutRequested);
    connect(m_filterCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, &AdminPage::reloadUsers);
    connect(m_usersTable, &QTableWidget::itemSelectionChanged, this, &AdminPage::updateSelectionDetails);
    connect(m_approveBtn, &QPushButton::clicked, this, [this] { setSelectedUserStatus("approved"); });
    connect(m_rejectBtn,  &QPushButton::clicked, this, [this] { setSelectedUserStatus("rejected"); });
    if (m_market) {
        connect(m_market, &MarketSimulator::pricesUpdated, this, &AdminPage::updateCompaniesTable);
        connect(m_market, &MarketSimulator::statusChanged, m_feedStatus, &QLabel::setText);
    }
}

void AdminPage::refresh()
{
    reloadUsers();
    updateCompaniesTable();
}

void AdminPage::reloadUsers()
{
    const auto allUsers = m_db->users();
    int pending = 0, approved = 0, rejected = 0;
    for (const UserRecord& u : allUsers) {
        if (u.status == "pending") ++pending;
        else if (u.status == "approved") ++approved;
        else if (u.status == "rejected") ++rejected;
    }
    m_countsLabel->setText(
        QString("Pending: %1 | Approved: %2 | Rejected: %3")
            .arg(pending).arg(approved).arg(rejected));

    const QString filter = m_filterCombo->currentData().toString();
    const auto rows = m_db->users(filter);

    m_usersTable->setRowCount(rows.size());
    for (int r = 0; r < rows.size(); ++r) {
        const UserRecord& u = rows[r];
        auto* idItem = new QTableWidgetItem(QString::number(u.id));
        idItem->setData(Qt::UserRole, u.id);
        m_usersTable->setItem(r, 0, idItem);
        m_usersTable->setItem(r, 1, new QTableWidgetItem(u.fullName));
        m_usersTable->setItem(r, 2, new QTableWidgetItem(u.nid));
        m_usersTable->setItem(r, 3, new QTableWidgetItem(u.phone));
        m_usersTable->setItem(r, 4, new QTableWidgetItem(Money::toTakaString(u.balance)));
        m_usersTable->setItem(r, 5, new QTableWidgetItem(u.cardMasked.isEmpty() ? "-" : u.cardMasked));
        m_usersTable->setItem(r, 6, new QTableWidgetItem(u.status));
    }

    if (!rows.isEmpty()) {
        m_usersTable->selectRow(0);
    }
    updateSelectionDetails();
}

int AdminPage::selectedUserId() const
{
    const int row = m_usersTable->currentRow();
    if (row < 0) return -1;
    const auto* item = m_usersTable->item(row, 0);
    return item ? item->data(Qt::UserRole).toInt() : -1;
}

void AdminPage::updateSelectionDetails()
{
    const int row = m_usersTable->currentRow();
    if (row < 0 || !m_usersTable->item(row, 0)) {
        m_detId->setText("-");
        m_detName->setText("-");
        m_detNid->setText("-");
        m_detPhone->setText("-");
        m_detBalance->setText("-");
        m_detCard->setText("-");
        m_detStatus->setText("-");
        m_approveBtn->setEnabled(false);
        m_rejectBtn->setEnabled(false);
        return;
    }

    m_detId->setText(m_usersTable->item(row, 0)->text());
    m_detName->setText(m_usersTable->item(row, 1)->text());
    m_detNid->setText(m_usersTable->item(row, 2)->text());
    m_detPhone->setText(m_usersTable->item(row, 3)->text());
    m_detBalance->setText("৳ " + m_usersTable->item(row, 4)->text());
    m_detCard->setText(m_usersTable->item(row, 5)->text());
    const QString status = m_usersTable->item(row, 6)->text();
    m_detStatus->setText(status);

    m_approveBtn->setEnabled(status != "approved");
    m_rejectBtn->setEnabled(status != "rejected");
}

void AdminPage::setSelectedUserStatus(const QString& status)
{
    const int uid = selectedUserId();
    if (uid < 0) return;

    QString err;
    if (!m_db->setUserStatus(uid, status, &err)) {
        QMessageBox::critical(this, "Error", err.isEmpty() ? "Failed to update user status." : err);
        return;
    }
    QMessageBox::information(this, "Updated",
        QString("User #%1 status changed to '%2'.").arg(uid).arg(status));
    reloadUsers();
}

void AdminPage::updateCompaniesTable()
{
    const auto comps = m_db->companies();
    if (m_compTable->rowCount() != comps.size()) {
        m_compTable->setRowCount(comps.size());
        for (int r = 0; r < comps.size(); ++r) {
            const Company& c = comps[r];
            m_compTable->setItem(r, 0, new QTableWidgetItem(c.ticker));
            m_compTable->setItem(r, 1, new QTableWidgetItem(c.name));
            m_compTable->setItem(r, 2, new QTableWidgetItem(c.sector));
            m_compTable->setItem(r, 3, new QTableWidgetItem);
            m_compTable->setItem(r, 4, new QTableWidgetItem);
            m_compTable->setItem(r, 5, new QTableWidgetItem(c.marketCap));
            m_compTable->setItem(r, 6, new QTableWidgetItem(QString::number(c.peRatio, 'f', 1)));
            m_compTable->setItem(r, 7, new QTableWidgetItem(QString::number(c.dividendYield, 'f', 1) + "%"));
            m_compTable->setItem(r, 8, new QTableWidgetItem);
        }
    }

    QStringList tickers;
    QVector<double> volumesK;
    tickers.reserve(comps.size());
    volumesK.reserve(comps.size());

    for (int r = 0; r < comps.size(); ++r) {
        const Company& c = comps[r];
        const MarketSeries ser = m_market ? m_market->series(c.id) : MarketSeries{};
        const Money::Paisa price = (ser.currentPrice > 0) ? ser.currentPrice : c.price;
        const double pct = m_market ? m_market->changePercent(c.id) : 0.0;

        m_compTable->item(r, 3)->setText(Money::toTakaString(price));
        auto* chgItem = m_compTable->item(r, 4);
        chgItem->setText(QString("%1%2%").arg(pct >= 0.0 ? "+" : "").arg(pct, 0, 'f', 2));
        chgItem->setForeground(pct >= 0.0 ? QColor(0x27, 0xae, 0x60) : QColor(0xe7, 0x4c, 0x3c));
        m_compTable->item(r, 8)->setText(QString::number(ser.volume));

        tickers.append(c.ticker);
        volumesK.append(static_cast<double>(ser.volume) / 1000.0);
    }
    m_barChart->setVolumes(tickers, volumesK);
}
