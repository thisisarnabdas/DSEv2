#pragma once
#include <QDialog>
#include <QString>

class QLabel;
class QPushButton;
class Database;
class MarketSimulator;
class PriceChartWidget;

class CompanyDialog : public QDialog {
    Q_OBJECT
public:
    CompanyDialog(Database* db, MarketSimulator* market, int userId, int companyId, QWidget* parent);

signals:
    void traded();

private:
    void buy();
    void sell();
    void reloadData();

    Database*         m_db;
    MarketSimulator*  m_market;
    int               m_userId;
    int               m_companyId;
    QString           m_ticker;
    QLabel*           m_headerInfo;
    QLabel*           m_price;
    PriceChartWidget* m_chart;
    QLabel*           m_sector;
    QLabel*           m_marketCap;
    QLabel*           m_peRatio;
    QLabel*           m_divYield;
    QLabel*           m_dayStats;
    QLabel*           m_volume;
    QLabel*           m_volatility;
    QLabel*           m_smaTrend;
    QLabel*           m_drawdown;
    QLabel*           m_holdingInfo;
    QLabel*           m_description;
    QLabel*           m_approvalNotice;
    QPushButton*      m_buyBtn;
    QPushButton*      m_sellBtn;
};
