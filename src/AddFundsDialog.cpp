#include "AddFundsDialog.h"
#include "CardValidator.h"
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QVBoxLayout>

AddFundsDialog::AddFundsDialog(QWidget* parent) : QDialog(parent)
{
    setWindowTitle("Add Funds to Wallet");
    setMinimumWidth(360);

    auto* root = new QVBoxLayout(this);
    auto* form = new QFormLayout;

    m_amountEdit = new QLineEdit(this);
    m_amountEdit->setPlaceholderText("e.g. 5000.00");
    m_amountEdit->setValidator(
        new QRegularExpressionValidator(QRegularExpression("\\d{0,15}(\\.\\d{0,2})?"), this));
    form->addRow("Amount (৳):", m_amountEdit);

    m_cardEdit = new QLineEdit(this);
    m_cardEdit->setPlaceholderText("e.g. 4532 0151 1283 0366");
    m_cardEdit->setMaxLength(23);
    form->addRow("Credit Card:", m_cardEdit);

    m_cardHint = new QLabel("Enter 13-19 digit card number (checked via Luhn algorithm)", this);
    m_cardHint->setWordWrap(true);
    form->addRow(QString(), m_cardHint);

    root->addLayout(form);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    if (auto* okBtn = buttons->button(QDialogButtonBox::Ok)) {
        okBtn->setText("Add Funds");
    }
    root->addWidget(buttons);

    connect(m_cardEdit, &QLineEdit::textChanged, this, &AddFundsDialog::updateCardHint);
    connect(buttons, &QDialogButtonBox::accepted, this, &AddFundsDialog::tryAccept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void AddFundsDialog::updateCardHint()
{
    const QString text = m_cardEdit->text().trimmed();
    if (text.isEmpty()) {
        m_cardHint->setText("Enter 13-19 digit card number (checked via Luhn algorithm)");
        return;
    }
    if (CardValidator::isValidLuhn(text)) {
        m_cardHint->setText(QString("Valid %1 (Luhn OK)").arg(CardValidator::cardBrand(text)));
    } else {
        m_cardHint->setText("Invalid credit card number (Luhn check failed)");
    }
}

void AddFundsDialog::tryAccept()
{
    const QString amtText = m_amountEdit->text().trimmed();
    if (amtText.isEmpty()) {
        QMessageBox::critical(this, "Error", "Please enter a valid amount");
        return;
    }
    const auto parsed = Money::parseTaka(amtText);
    if (!parsed || *parsed <= 0) {
        QMessageBox::critical(this, "Error", "Please enter a valid positive number");
        return;
    }

    const QString cardText = m_cardEdit->text().trimmed();
    if (!CardValidator::isValidLuhn(cardText)) {
        QMessageBox::critical(this, "Error", "Invalid credit card number (failed Luhn algorithm check)");
        return;
    }

    m_amount = *parsed;
    m_maskedCard = CardValidator::maskCard(cardText);
    accept();
}
