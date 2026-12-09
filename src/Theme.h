#pragma once
#include <QObject>

class Theme : public QObject {
    Q_OBJECT
public:
    enum class Mode { Dark, Light };
    enum class Preference { Light, Dark, Automatic };

    static Theme& instance();
    static Mode systemMode();

    Mode mode() const { return m_mode; }
    Preference preference() const { return m_pref; }

    void setMode(Mode m);
    void setPreference(Preference pref);
    void toggle();

signals:
    void changed(Mode mode);
    void preferenceChanged(Preference pref);

private:
    Theme() = default;
    void apply();
    void ensureSystemHook();

    Mode       m_mode = Mode::Dark;
    Preference m_pref = Preference::Automatic;
    bool       m_systemHooked = false;
};
