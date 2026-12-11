#pragma once
#include <QMainWindow>
#include "Theme.h"
#include "MarketSimulator.h"

class QAction;
class QStackedWidget;
class QWidget;
class Database;
class MarketSimulator;
class LandingPage;
class LoginPage;
class SignupPage;
class DashboardPage;
class AdminPage;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(Database* db, QWidget* parent = nullptr);

private slots:
    void showLanding();
    void showLogin();
    void showSignup();
    void showDashboard(int userId);
    void showDemo();
    void showAdmin();

private:
    void setupMenuBar();
    void syncThemeMenu(Theme::Preference pref);
    void syncDataSourceMenu(MarketSimulator::DataSource src);

    Database*        m_db;
    MarketSimulator* m_market;
    QStackedWidget*  m_stack;
    QWidget*         m_authShell;
    QStackedWidget*  m_authStack;
    LandingPage*     m_landing;
    LoginPage*       m_login;
    SignupPage*      m_signup;
    DashboardPage*   m_dashboard;
    AdminPage*       m_admin;
    QAction*         m_lightAct;
    QAction*         m_darkAct;
    QAction*         m_autoAct;
    QAction*         m_liveAct;
    QAction*         m_simAct;
};
