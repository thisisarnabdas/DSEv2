#include "LandingPage.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QFrame>
#include <QPixmap>
#include <QResizeEvent>
#include <QShowEvent>
#include <QtGlobal>

LandingPage::LandingPage(QWidget* parent) : QWidget(parent)
{
    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // Left: hero image (CTkImage login.jpg 400x600, scaled to fill)
    m_heroSrc = QPixmap(":/images/login.jpg");
    m_hero = new QLabel(this);
    m_hero->setAlignment(Qt::AlignCenter);
    m_hero->setMinimumWidth(200);
    m_hero->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    root->addWidget(m_hero, 1);

    // Right: card
    auto* card = new QFrame(this);
    card->setFrameShape(QFrame::StyledPanel);
    card->setFrameShadow(QFrame::Raised);
    auto* col = new QVBoxLayout(card);
    col->setContentsMargins(20, 30, 20, 20);
    col->setSpacing(10);

    auto* logo = new QLabel(card);
    logo->setPixmap(QPixmap(":/images/logo.png").scaled(100, 100, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    logo->setAlignment(Qt::AlignCenter);
    col->addWidget(logo);
    col->addSpacing(30);

    auto* loginBtn = new QPushButton("Login", card);
    col->addWidget(loginBtn);

    auto* signBtn = new QPushButton("Sign-Up", card);
    col->addWidget(signBtn);

    auto* closeBtn = new QPushButton("Close App", card);
    col->addWidget(closeBtn);

    col->addStretch(1);

    auto* right = new QWidget(this);
    auto* rightLay = new QVBoxLayout(right);
    rightLay->setContentsMargins(10, 10, 10, 10);
    rightLay->addWidget(card);
    root->addWidget(right, 1);

    connect(loginBtn,   &QPushButton::clicked, this, &LandingPage::loginRequested);
    connect(signBtn,    &QPushButton::clicked, this, &LandingPage::signupRequested);
    connect(closeBtn,   &QPushButton::clicked, this, &LandingPage::closeRequested);
}

void LandingPage::resizeEvent(QResizeEvent* e)
{
    QWidget::resizeEvent(e);
    updateHero();
}

void LandingPage::showEvent(QShowEvent* e)
{
    QWidget::showEvent(e);
    updateHero();
}

void LandingPage::updateHero()
{
    if (m_heroSrc.isNull() || m_hero->size().isEmpty()) return;
    // Scale with the real DPR so it is sharp on fractional-scaled outputs, and
    // center-crop to exact target pixels so QLabel never overflows or forces growth.
    const qreal dpr = devicePixelRatioF();
    const QSize targetPx(qMax(1, qRound(m_hero->width() * dpr)),
                         qMax(1, qRound(m_hero->height() * dpr)));
    QPixmap scaled = m_heroSrc.scaled(targetPx, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    const int x = qMax(0, (scaled.width()  - targetPx.width())  / 2);
    const int y = qMax(0, (scaled.height() - targetPx.height()) / 2);
    QPixmap cropped = scaled.copy(x, y, targetPx.width(), targetPx.height());
    cropped.setDevicePixelRatio(dpr);
    m_hero->setPixmap(cropped);
}
