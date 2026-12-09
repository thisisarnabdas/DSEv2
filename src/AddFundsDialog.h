#pragma once
#include "Money.h"
#include <QDialog>
#include <QString>

class QLabel;
class QLineEdit;

class AddFundsDialog : public QDialog {
    Q_OBJECT
public:
    explicit AddFundsDialog(QWidget* parent = nullptr);

    Money::Paisa amount() const { return m_amount; }
    QString maskedCard() const { return m_maskedCard; }

private:
    void updateCardHint();
    void tryAccept();

    QLineEdit*   m_amountEdit;
    QLineEdit*   m_cardEdit;
    QLabel*      m_cardHint;
    Money::Paisa m_amount = 0;
    QString      m_maskedCard;
};
