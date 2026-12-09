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
#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QResizeEvent>
#include <QShowEvent>
#include <QSizePolicy>
#include <QIcon>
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
