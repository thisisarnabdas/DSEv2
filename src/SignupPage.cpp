#include "SignupPage.h"
#include "CardValidator.h"
#include "Database.h"
#include "Money.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QFrame>
#include <QMessageBox>
#include <QPixmap>
#include <QRegularExpression>
#include <QRegularExpressionValidator>

SignupPage::SignupPage(Database* db, QWidget* parent) : QWidget(parent), m_db(db)
{
    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(10, 10, 10, 10);
    root->addStretch(1);

    auto* card = new QFrame(this);
    card->setFrameShape(QFrame::StyledPanel);
    card->setFrameShadow(QFrame::Raised);
    auto* col = new QVBoxLayout(card);
    col->setContentsMargins(20, 10, 20, 10);
    col->setSpacing(6);

    auto* logo = new QLabel(card);
    logo->setPixmap(QPixmap(":/images/logo.png").scaled(70, 70, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    logo->setAlignment(Qt::AlignCenter);
    col->addWidget(logo);
    col->addSpacing(8);

    auto mk = [&](const QString& ph, bool pw = false) {
        auto* e = new QLineEdit(card);
        e->setPlaceholderText(ph);
        if (pw) e->setEchoMode(QLineEdit::Password);
        col->addWidget(e);
        return e;
    };
    m_name    = mk("Full Name");
    m_nid     = mk("NID Number (12 digits)");
    m_phone   = mk("Phone Number (01XXXXXXXXX)");
    m_pass    = mk("Password", true);
    m_pass2   = mk("Confirm Password", true);
    m_balance = mk("Initial Balance (৳)");
    m_card    = mk("Credit Card Number (required for initial balance)");
    m_card->setMaxLength(23);

    m_cardHint = new QLabel("Card checked with Luhn algorithm (required if initial balance > 0)", card);
    m_cardHint->setWordWrap(true);
    col->addWidget(m_cardHint);

    // Soft validators: stop obviously wrong input at keystroke level; final
    // regex check still runs on submit to match the original error messages.
    m_nid->setValidator(new QRegularExpressionValidator(QRegularExpression("\\d{0,12}"), this));
    m_phone->setValidator(new QRegularExpressionValidator(QRegularExpression("\\d{0,11}"), this));
    m_balance->setValidator(new QRegularExpressionValidator(QRegularExpression("\\d{0,15}(\\.\\d{0,2})?"), this));

    auto* signBtn = new QPushButton("Sign-Up", card);
    signBtn->setDefault(true);
    col->addWidget(signBtn);

    auto* back = new QPushButton("Back", card);
    col->addWidget(back);
    col->addStretch(1);

    root->addWidget(card, 1);

    connect(m_card,    &QLineEdit::textChanged,   this, &SignupPage::updateCardHint);
    connect(signBtn,   &QPushButton::clicked,     this, &SignupPage::submit);
    connect(m_card,    &QLineEdit::returnPressed, this, &SignupPage::submit);
    connect(back,      &QPushButton::clicked,     this, &SignupPage::backRequested);
}

void SignupPage::clear()
{
    for (auto* e : {m_name, m_nid, m_phone, m_pass, m_pass2, m_balance, m_card}) e->clear();
    m_cardHint->setText("Card checked with Luhn algorithm (required if initial balance > 0)");
}
void SignupPage::focusFirst() { m_name->setFocus(); }

void SignupPage::updateCardHint()
{
    const QString text = m_card->text().trimmed();
    if (text.isEmpty()) {
        m_cardHint->setText("Card checked with Luhn algorithm (required if initial balance > 0)");
        return;
    }
    if (CardValidator::isValidLuhn(text)) {
        m_cardHint->setText(QString("Valid %1 (Luhn OK)").arg(CardValidator::cardBrand(text)));
    } else {
        m_cardHint->setText("Invalid credit card number (Luhn check failed)");
    }
}

void SignupPage::submit()
{
    const QString name = m_name->text().trimmed();
    const QString nid = m_nid->text().trimmed();
    const QString phone = m_phone->text().trimmed();
    const QString p1 = m_pass->text();
    const QString p2 = m_pass2->text();
    const QString bal = m_balance->text().trimmed();
    const QString cardText = m_card->text().trimmed();

    if (name.isEmpty() || nid.isEmpty() || phone.isEmpty() || p1.isEmpty() || bal.isEmpty()) {
        QMessageBox::critical(this, "Error", "Fill in all details");
        return;
    }
    if (!QRegularExpression("^\\d{12}$").match(nid).hasMatch()) {
        QMessageBox::critical(this, "Error", "Invalid nid number");
        return;
    }
    if (!QRegularExpression("^01\\d{9}$").match(phone).hasMatch()) {
        QMessageBox::critical(this, "Error", "Invalid phone number");
        return;
    }
    if (p1 != p2) {
        QMessageBox::critical(this, "Error", "Passwords do not match");
        return;
    }
    const auto paisa = Money::parseTaka(bal);
    if (!paisa || *paisa < 0) {
        QMessageBox::critical(this, "Error", "Invalid balance");
        return;
    }
    if ((*paisa > 0 || !cardText.isEmpty()) && !CardValidator::isValidLuhn(cardText)) {
        QMessageBox::critical(this, "Error", "Invalid credit card number (failed Luhn check)");
        return;
    }

    QString err;
    const QString masked = cardText.isEmpty() ? QString() : CardValidator::maskCard(cardText);
    if (!m_db->registerUser(name, nid, phone, p1, *paisa, &err, masked)) {
        QMessageBox::critical(this, "Error", err.isEmpty() ? "Registration failed" : err);
        return;
    }
    QMessageBox::information(
        this,
        "Application Submitted",
        "Application successful and under review.\n\n"
        "Your account will be enabled for transactions once an administrator approves your application.");
    clear();
    emit registered();
}
