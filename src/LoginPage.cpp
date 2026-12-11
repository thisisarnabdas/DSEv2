#include "LoginPage.h"
#include "Database.h"
#include <QVBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QFrame>
#include <QMessageBox>
#include <QPixmap>

LoginPage::LoginPage(Database* db, QWidget* parent) : QWidget(parent), m_db(db)
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(10, 10, 10, 10);

    auto* card = new QFrame(this);
    card->setFrameShape(QFrame::StyledPanel);
    card->setFrameShadow(QFrame::Raised);
    auto* col = new QVBoxLayout(card);
    col->setContentsMargins(20, 20, 20, 20);
    col->setSpacing(10);

    auto* logo = new QLabel(card);
    logo->setPixmap(QPixmap(":/images/logo.png").scaled(100, 100, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    logo->setAlignment(Qt::AlignCenter);
    col->addWidget(logo);
    col->addSpacing(30);

    m_phone = new QLineEdit(card);
    m_phone->setPlaceholderText("Phone Number, 'demo', or Admin ID");
    m_phone->setMaxLength(32);
    col->addWidget(m_phone);

    m_password = new QLineEdit(card);
    m_password->setPlaceholderText("Password");
    m_password->setEchoMode(QLineEdit::Password);
    col->addWidget(m_password);

    auto* loginBtn = new QPushButton("Login", card);
    loginBtn->setDefault(true);
    col->addWidget(loginBtn);

    auto* back = new QPushButton("Back", card);
    col->addWidget(back);
    col->addStretch(1);

    root->addWidget(card);

    connect(loginBtn,   &QPushButton::clicked,     this, &LoginPage::attemptLogin);
    connect(m_password, &QLineEdit::returnPressed, this, &LoginPage::attemptLogin);
    connect(m_phone,    &QLineEdit::returnPressed, m_password, qOverload<>(&QWidget::setFocus));
    connect(back,       &QPushButton::clicked,     this, &LoginPage::backRequested);
}

void LoginPage::clear() { m_phone->clear(); m_password->clear(); }
void LoginPage::focusFirst() { m_phone->setFocus(); }

void LoginPage::attemptLogin()
{
    const QString idText = m_phone->text().trimmed();
    const QString pw = m_password->text();

    if (Database::isAdminCredentials(idText, pw)) {
        clear();
        emit adminLoggedIn();
        return;
    }
    if (Database::isDemoCredentials(idText, pw)) {
        clear();
        emit demoLoggedIn();
        return;
    }

    const auto id = m_db->login(idText, pw);
    if (id) {
        clear();
        emit loggedIn(*id);
    } else {
        QMessageBox::critical(this, "Error", "Invalid Credentials");
    }
}
