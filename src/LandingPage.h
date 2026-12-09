#pragma once
#include <QWidget>
#include <QPixmap>

class QLabel;
class QResizeEvent;
class QShowEvent;

class LandingPage : public QWidget {
    Q_OBJECT
public:
    explicit LandingPage(QWidget* parent = nullptr);

signals:
    void loginRequested();
    void signupRequested();
    void closeRequested();

protected:
    void resizeEvent(QResizeEvent* e) override;
    void showEvent(QShowEvent* e) override;

private:
    void updateHero();

    QLabel*      m_hero;
    QPixmap      m_heroSrc;
};
