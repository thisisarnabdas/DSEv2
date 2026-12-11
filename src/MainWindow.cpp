#include "MainWindow.h"
#include "Database.h"
#include "LandingPage.h"
#include "LoginPage.h"
#include "SignupPage.h"
#include "DashboardPage.h"
#include "AdminPage.h"
#include <QAction>
#include <QActionGroup>
#include <QDesktopServices>
#include <QHBoxLayout>
#include <QIcon>
#include <QKeySequence>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPixmap>
#include <QResizeEvent>
#include <QShowEvent>
#include <QSizePolicy>
#include <QStackedWidget>
#include <QUrl>
#include <QWidget>
#include <QtGlobal>

namespace {

// Persistent splash image shown alongside Landing, Login, and Sign-Up pages.
class HeroLabel final : public QLabel {
public:
    explicit HeroLabel(QWidget* parent = nullptr)
        : QLabel(parent), m_src(":/images/login.jpg")
    {
        setObjectName("splashHero");
        setAlignment(Qt::AlignCenter);
        setMinimumWidth(200);
        setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    }

protected:
    void resizeEvent(QResizeEvent* e) override
    {
        QLabel::resizeEvent(e);
        updateScaled();
    }

    void showEvent(QShowEvent* e) override
    {
        QLabel::showEvent(e);
        updateScaled();
    }

private:
    void updateScaled()
    {
        if (m_src.isNull() || size().isEmpty()) return;
        const qreal dpr = devicePixelRatioF();
        const QSize targetPx(qMax(1, qRound(width() * dpr)),
                             qMax(1, qRound(height() * dpr)));
        QPixmap scaled = m_src.scaled(targetPx, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
        const int x = qMax(0, (scaled.width()  - targetPx.width())  / 2);
        const int y = qMax(0, (scaled.height() - targetPx.height()) / 2);
        QPixmap cropped = scaled.copy(x, y, targetPx.width(), targetPx.height());
        cropped.setDevicePixelRatio(dpr);
        setPixmap(cropped);
    }

    QPixmap m_src;
};

} // namespace

MainWindow::MainWindow(Database* db, QWidget* parent)
    : QMainWindow(parent), m_db(db)
{
    setWindowTitle("DSEv2 — Dhaka Stock Exchange");
    setWindowIcon(QIcon(":/images/logo.png"));   // ignored on Wayland; app_id/.desktop supplies it
    resize(1024, 680);
    setMinimumSize(500, 400);

    m_market = new MarketSimulator(m_db, this);
    m_market->setDataSource(MarketSimulator::DataSource::LiveDse);

    setupMenuBar();

    m_stack = new QStackedWidget(this);
    m_stack->setObjectName("mainStack");
    setCentralWidget(m_stack);

    m_authShell = new QWidget(this);
    auto* authLay = new QHBoxLayout(m_authShell);
    authLay->setContentsMargins(0, 0, 0, 0);
    authLay->setSpacing(0);
    authLay->addWidget(new HeroLabel(m_authShell), 1);

    m_authStack = new QStackedWidget(m_authShell);
    m_authStack->setObjectName("authStack");
    authLay->addWidget(m_authStack, 1);

    m_landing   = new LandingPage(m_authStack);
    m_login     = new LoginPage(m_db, m_authStack);
    m_signup    = new SignupPage(m_db, m_authStack);
    m_dashboard = new DashboardPage(m_db, m_market, this);
    m_admin     = new AdminPage(m_db, m_market, this);

    m_authStack->addWidget(m_landing);
    m_authStack->addWidget(m_login);
    m_authStack->addWidget(m_signup);

    m_stack->addWidget(m_authShell);
    m_stack->addWidget(m_dashboard);
    m_stack->addWidget(m_admin);

    connect(m_landing, &LandingPage::loginRequested,  this, &MainWindow::showLogin);
    connect(m_landing, &LandingPage::signupRequested, this, &MainWindow::showSignup);
    connect(m_landing, &LandingPage::demoRequested,   this, &MainWindow::showDemo);

    connect(m_login,     &LoginPage::backRequested,     this, &MainWindow::showLanding);
    connect(m_login,     &LoginPage::loggedIn,          this, &MainWindow::showDashboard);
    connect(m_login,     &LoginPage::adminLoggedIn,     this, &MainWindow::showAdmin);
    connect(m_login,     &LoginPage::demoLoggedIn,      this, &MainWindow::showDemo);
    connect(m_signup,    &SignupPage::backRequested,    this, &MainWindow::showLanding);
    connect(m_signup,    &SignupPage::registered,       this, &MainWindow::showLanding);
    connect(m_dashboard, &DashboardPage::logoutRequested, this, &MainWindow::showLanding);
    connect(m_admin,     &AdminPage::logoutRequested,   this, &MainWindow::showLanding);

    showLanding();
}

void MainWindow::setupMenuBar()
{
    auto* viewMenu = menuBar()->addMenu("&View");
    viewMenu->setObjectName("viewMenu");

    auto* themeMenu = viewMenu->addMenu("&Theme");
    themeMenu->setObjectName("themeMenu");

    auto* themeGroup = new QActionGroup(themeMenu);
    themeGroup->setExclusive(true);

    m_lightAct = themeMenu->addAction("&Light");
    m_lightAct->setObjectName("themeLightAction");
    m_lightAct->setCheckable(true);
    themeGroup->addAction(m_lightAct);

    m_darkAct = themeMenu->addAction("&Dark");
    m_darkAct->setObjectName("themeDarkAction");
    m_darkAct->setCheckable(true);
    themeGroup->addAction(m_darkAct);

    m_autoAct = themeMenu->addAction("&Automatic");
    m_autoAct->setObjectName("themeAutoAction");
    m_autoAct->setCheckable(true);
    themeGroup->addAction(m_autoAct);

    connect(m_lightAct, &QAction::triggered, this, [] {
        Theme::instance().setPreference(Theme::Preference::Light);
    });
    connect(m_darkAct, &QAction::triggered, this, [] {
        Theme::instance().setPreference(Theme::Preference::Dark);
    });
    connect(m_autoAct, &QAction::triggered, this, [] {
        Theme::instance().setPreference(Theme::Preference::Automatic);
    });
    connect(&Theme::instance(), &Theme::preferenceChanged, this, &MainWindow::syncThemeMenu);
    syncThemeMenu(Theme::instance().preference());

    auto* dataMenu = viewMenu->addMenu("&Market Data");
    dataMenu->setObjectName("marketDataMenu");

    auto* dataGroup = new QActionGroup(dataMenu);
    dataGroup->setExclusive(true);

    m_liveAct = dataMenu->addAction("&Live DSE (dsebd.org)");
    m_liveAct->setObjectName("marketLiveAction");
    m_liveAct->setCheckable(true);
    dataGroup->addAction(m_liveAct);

    m_simAct = dataMenu->addAction("&Simulated (GSL)");
    m_simAct->setObjectName("marketSimAction");
    m_simAct->setCheckable(true);
    dataGroup->addAction(m_simAct);

    dataMenu->addSeparator();

    auto* refreshAct = dataMenu->addAction("&Refresh Live DSE Now");
    refreshAct->setObjectName("marketRefreshAction");
    refreshAct->setShortcut(QKeySequence::Refresh);

    connect(m_liveAct, &QAction::triggered, this, [this] {
        m_market->setDataSource(MarketSimulator::DataSource::LiveDse);
    });
    connect(m_simAct, &QAction::triggered, this, [this] {
        m_market->setDataSource(MarketSimulator::DataSource::Simulated);
    });
    connect(refreshAct, &QAction::triggered, this, [this] {
        if (m_market->dataSource() != MarketSimulator::DataSource::LiveDse) {
            m_market->setDataSource(MarketSimulator::DataSource::LiveDse);
        } else {
            m_market->refreshLiveNow();
        }
    });
    connect(m_market, &MarketSimulator::dataSourceChanged, this, &MainWindow::syncDataSourceMenu);
    syncDataSourceMenu(m_market->dataSource());

    auto* helpMenu = menuBar()->addMenu("&Help");
    helpMenu->setObjectName("helpMenu");

    auto* aboutAct = helpMenu->addAction("&About DSEv2");
    aboutAct->setObjectName("aboutAction");
    connect(aboutAct, &QAction::triggered, this, [this] {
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

    auto* bugAct = helpMenu->addAction("&Report a Bug...");
    bugAct->setObjectName("reportBugAction");
    connect(bugAct, &QAction::triggered, this, [] {
        QDesktopServices::openUrl(QUrl("https://github.com/thisisarnabdas/DSEv2/issues/new"));
    });

    auto* repoAct = helpMenu->addAction("View &Repository");
    repoAct->setObjectName("viewRepoAction");
    connect(repoAct, &QAction::triggered, this, [] {
        QDesktopServices::openUrl(QUrl("https://github.com/thisisarnabdas/DSEv2"));
    });

    helpMenu->addSeparator();

    auto* licAct = helpMenu->addAction("&License (GPLv3)");
    licAct->setObjectName("licenseAction");
    connect(licAct, &QAction::triggered, this, [this] {
        QMessageBox::information(
            this,
            "License — GNU GPLv3",
            "DSEv2 is free software licensed under the GNU General Public License v3.0 (GPLv3).\n\n"
            "You can read the full license in the LICENSE file distributed with the source code or at:\n"
            "https://github.com/thisisarnabdas/DSEv2/blob/main/LICENSE");
    });
}

void MainWindow::syncThemeMenu(Theme::Preference pref)
{
    m_lightAct->setChecked(pref == Theme::Preference::Light);
    m_darkAct->setChecked(pref == Theme::Preference::Dark);
    m_autoAct->setChecked(pref == Theme::Preference::Automatic);
}

void MainWindow::syncDataSourceMenu(MarketSimulator::DataSource src)
{
    m_liveAct->setChecked(src == MarketSimulator::DataSource::LiveDse);
    m_simAct->setChecked(src == MarketSimulator::DataSource::Simulated);
}

void MainWindow::showLanding()
{
    m_login->clear();
    m_signup->clear();
    m_stack->setCurrentWidget(m_authShell);
    m_authStack->setCurrentWidget(m_landing);
}

void MainWindow::showLogin()
{
    m_stack->setCurrentWidget(m_authShell);
    m_authStack->setCurrentWidget(m_login);
    m_login->focusFirst();
}

void MainWindow::showSignup()
{
    m_stack->setCurrentWidget(m_authShell);
    m_authStack->setCurrentWidget(m_signup);
    m_signup->focusFirst();
}

void MainWindow::showDashboard(int userId)
{
    m_dashboard->setUser(userId);
    m_stack->setCurrentWidget(m_dashboard);
}

void MainWindow::showDemo()
{
    m_db->resetDemoSession();
    showDashboard(Database::kDemoUserId);
}

void MainWindow::showAdmin()
{
    m_admin->refresh();
    m_stack->setCurrentWidget(m_admin);
}
