#pragma once
#include <QWidget>

class QLabel;
class QLineEdit;
class Database;

class SignupPage : public QWidget {
    Q_OBJECT
public:
    explicit SignupPage(Database* db, QWidget* parent = nullptr);
    void clear();
    void focusFirst();

signals:
    void registered();
    void backRequested();

private:
    void updateCardHint();
    void submit();

    Database*  m_db;
    QLineEdit* m_name;
    QLineEdit* m_nid;
    QLineEdit* m_phone;
    QLineEdit* m_pass;
    QLineEdit* m_pass2;
    QLineEdit* m_balance;
    QLineEdit* m_card;
    QLabel*    m_cardHint;
};
