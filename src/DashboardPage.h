#pragma once
#include <QWidget>
#include <QPointer>
#include "Theme.h"

class QLabel;
class QPushButton;
class QTableWidget;
class QVBoxLayout;
class Database;
class MarketSimulator;
class PriceChartWidget;
class PortfolioChartWidget;
class CompanyDialog;

class DashboardPage : public QWidget {
    Q_OBJECT
public:
    DashboardPage(Database* db, MarketSimulator* market, QWidget* parent = nullptr);
    void setUser(int userId);

signals:
    void logoutRequested();

private:
    void refresh();
    void updateLivePrices();
    void updateSelectedChart();
    void updatePortfolioChart();
    void addFunds();
    void openCompany(int companyId);
    void logout();
    void onThemeChanged(Theme::Mode m);
    int  selectedCompanyId() const;

    Database*               m_db;
    MarketSimulator*        m_market;
    int                     m_userId = -1;
    QLabel*                 m_statusBanner;
    QLabel*                 m_feedStatus;
    QLabel*                 m_balance;
    QPushButton*            m_addBtn;
    QVBoxLayout*            m_holdingsLay;
    PortfolioChartWidget*   m_portChart;
    QTableWidget*           m_watchTable;
    PriceChartWidget*       m_chart;
    QLabel*                 m_companyQuickInfo;
    QList<QLabel*>          m_bagIcons;
    QPointer<CompanyDialog> m_dialog;   // only one popup at a time, like `top`
};
