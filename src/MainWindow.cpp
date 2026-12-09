#include "MainWindow.h"
#include "LandingPage.h"
#include "LoginPage.h"
#include "SignupPage.h"
#include "DashboardPage.h"
#include "AdminPage.h"
#include "MarketSimulator.h"
#include <QStackedWidget>
#include <QToolBar>
#include <QPushButton>
#include <QMessageBox>
#include <QWidget>
#include <QSizePolicy>
#include <QIcon>

MainWindow::MainWindow(Database* db, QWidget* parent)
    : QMainWindow(parent), m_db(db)
{
    setWindowTitle("DSEv2 — Dhaka Stock Exchange");
    setWindowIcon(QIcon(":/images/logo.png"));   // ignored on Wayland; app_id/.desktop supplies it
    resize(1024, 680);
    setMinimumSize(500, 400);

    m_market = new MarketSimulator(m_db, this);
    m_market->start(2000);

    auto* bar = addToolBar("Theme");
    bar->setObjectName("themeToolBar");
    bar->setMovable(false);
    bar->setFloatable(false);
    bar->setContextMenuPolicy(Qt::PreventContextMenu);

    auto* spacer = new QWidget(bar);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    bar->addWidget(spacer);

    auto* aboutBtn = new QPushButton("About", bar);
    aboutBtn->setObjectName("aboutButton");
    bar->addWidget(aboutBtn);

    m_themeBtn = new QPushButton(bar);
    m_themeBtn->setObjectName("themeToggleButton");
    m_themeBtn->setCheckable(true);
    bar->addWidget(m_themeBtn);

    connect(aboutBtn, &QPushButton::clicked, this, [this] {
        QMessageBox::about(
            this,
            "About DSEv2",
            "DSEv2 (Dhaka Stock Exchange) v2.0\n"
            "License: GNU General Public License v3.0 (GPLv3)\n\n"
            "Components:\n"
            "- Qt 6 Charts (GPLv3)\n"
            "- GNU Scientific Library / GSL (GPLv3)\n"
            "- Qt 6 Widgets (LGPLv3)\n"
            "- SQLite3 (Public Domain)");
    });
    connect(m_themeBtn, &QPushButton::clicked, this, [](bool dark) {
        Theme::instance().setMode(dark ? Theme::Mode::Dark : Theme::Mode::Light);
    });
    connect(&Theme::instance(), &Theme::changed, this, &MainWindow::updateThemeButton);
    updateThemeButton(Theme::instance().mode());

    m_stack = new QStackedWidget(this);
    setCentralWidget(m_stack);

    m_landing   = new LandingPage(this);
    m_login     = new LoginPage(m_db, this);
    m_signup    = new SignupPage(m_db, this);
    m_dashboard = new DashboardPage(m_db, m_market, this);
    m_admin     = new AdminPage(m_db, m_market, this);

    m_stack->addWidget(m_landing);
    m_stack->addWidget(m_login);
    m_stack->addWidget(m_signup);
    m_stack->addWidget(m_dashboard);
    m_stack->addWidget(m_admin);

    connect(m_landing, &LandingPage::loginRequested,  this, &MainWindow::showLogin);
    connect(m_landing, &LandingPage::signupRequested, this, &MainWindow::showSignup);
    connect(m_landing, &LandingPage::closeRequested,  this, &QWidget::close);

    connect(m_login,     &LoginPage::backRequested,     this, &MainWindow::showLanding);
    connect(m_login,     &LoginPage::loggedIn,          this, &MainWindow::showDashboard);
    connect(m_login,     &LoginPage::adminLoggedIn,     this, &MainWindow::showAdmin);
    connect(m_signup,    &SignupPage::backRequested,    this, &MainWindow::showLanding);
    connect(m_signup,    &SignupPage::registered,       this, &MainWindow::showLanding);
    connect(m_dashboard, &DashboardPage::logoutRequested, this, &MainWindow::showLanding);
    connect(m_admin,     &AdminPage::logoutRequested,   this, &MainWindow::showLanding);

    showLanding();
}

void MainWindow::showLanding()  { m_login->clear(); m_signup->clear(); m_stack->setCurrentWidget(m_landing); }
void MainWindow::showLogin()    { m_stack->setCurrentWidget(m_login);  m_login->focusFirst(); }
void MainWindow::showSignup()   { m_stack->setCurrentWidget(m_signup); m_signup->focusFirst(); }
void MainWindow::showDashboard(int userId)
{
    m_dashboard->setUser(userId);
    m_stack->setCurrentWidget(m_dashboard);
}

void MainWindow::showAdmin()
{
    m_admin->refresh();
    m_stack->setCurrentWidget(m_admin);
}

void MainWindow::updateThemeButton(Theme::Mode mode)
{
    const bool dark = (mode == Theme::Mode::Dark);
    m_themeBtn->setChecked(dark);
    m_themeBtn->setText(dark ? "Dark Mode" : "Light Mode");
    m_themeBtn->setToolTip(dark ? "Switch to Light Mode" : "Switch to Dark Mode");
}
