#pragma once
#include <QWidget>

class QComboBox;
class QLabel;
class QPushButton;
class QTableWidget;
class Database;
class MarketSimulator;
class MarketBarChartWidget;

class AdminPage : public QWidget {
    Q_OBJECT
public:
    AdminPage(Database* db, MarketSimulator* market, QWidget* parent = nullptr);
    void refresh();

signals:
    void logoutRequested();

private:
    void reloadUsers();
    void updateSelectionDetails();
    void updateCompaniesTable();
    void setSelectedUserStatus(const QString& status);
    int selectedUserId() const;

    Database*        m_db;
    MarketSimulator* m_market;
    QLabel*          m_countsLabel;
    QLabel*          m_feedStatus;
    QComboBox*       m_filterCombo;
    QTableWidget*    m_usersTable;
    QLabel*          m_detId;
    QLabel*          m_detName;
    QLabel*          m_detNid;
    QLabel*          m_detPhone;
    QLabel*          m_detBalance;
    QLabel*          m_detCard;
    QLabel*          m_detStatus;
    QPushButton*     m_approveBtn;
    QPushButton*          m_rejectBtn;
    QTableWidget*         m_compTable;
    MarketBarChartWidget* m_barChart;
};
