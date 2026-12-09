#pragma once
#include <QWidget>

class LandingPage : public QWidget {
    Q_OBJECT
public:
    explicit LandingPage(QWidget* parent = nullptr);

signals:
    void loginRequested();
    void signupRequested();
    void closeRequested();
};
