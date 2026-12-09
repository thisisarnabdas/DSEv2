#pragma once
#include <QObject>

class Theme : public QObject {
    Q_OBJECT
public:
    enum class Mode { Dark, Light };
    static Theme& instance();

    Mode mode() const { return m_mode; }
    void setMode(Mode m);
    void toggle();

signals:
    void changed(Mode mode);

private:
    Theme() = default;
    void apply();
    Mode m_mode = Mode::Dark;
};
