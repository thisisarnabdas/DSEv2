#pragma once
#include <QWidget>

class QLineEdit;
class Database;

class LoginPage : public QWidget {
    Q_OBJECT
public:
    explicit LoginPage(Database* db, QWidget* parent = nullptr);
    void clear();
    void focusFirst();

signals:
    void loggedIn(int userId);
    void adminLoggedIn();
    void demoLoggedIn();
    void backRequested();

private:
    void attemptLogin();

    Database*  m_db;
    QLineEdit* m_phone;
    QLineEdit* m_password;
};
