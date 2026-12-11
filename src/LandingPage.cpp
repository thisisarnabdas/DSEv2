#include "LandingPage.h"
#include <QFrame>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QVBoxLayout>

LandingPage::LandingPage(QWidget* parent) : QWidget(parent)
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(10, 10, 10, 10);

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

    auto* demoBtn = new QPushButton("Try Demo Account", card);
    demoBtn->setObjectName("demoButton");
    col->addWidget(demoBtn);

    col->addStretch(1);
    root->addWidget(card);

    connect(loginBtn, &QPushButton::clicked, this, &LandingPage::loginRequested);
    connect(signBtn,  &QPushButton::clicked, this, &LandingPage::signupRequested);
    connect(demoBtn,  &QPushButton::clicked, this, &LandingPage::demoRequested);
}
