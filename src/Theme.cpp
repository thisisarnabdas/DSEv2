#include "Theme.h"
#include <QApplication>
#include <QGuiApplication>
#include <QPalette>
#include <QStyleFactory>
#include <QStyleHints>

Theme& Theme::instance() { static Theme t; return t; }

Theme::Mode Theme::systemMode()
{
    if (auto* hints = QGuiApplication::styleHints()) {
        if (hints->colorScheme() == Qt::ColorScheme::Light) return Mode::Light;
    }
    return Mode::Dark;
}

void Theme::ensureSystemHook()
{
    if (m_systemHooked) return;
    m_systemHooked = true;
    if (auto* hints = QGuiApplication::styleHints()) {
        connect(hints, &QStyleHints::colorSchemeChanged, this, [this](Qt::ColorScheme) {
            if (m_pref == Preference::Automatic) {
                setPreference(Preference::Automatic);
            }
        });
    }
}

void Theme::setMode(Mode m)
{
    setPreference(m == Mode::Dark ? Preference::Dark : Preference::Light);
}

void Theme::setPreference(Preference pref)
{
    ensureSystemHook();

    const bool prefChanged = (pref != m_pref) || !qApp->property("themeApplied").toBool();
    m_pref = pref;

    const Mode target = (pref == Preference::Automatic)
        ? systemMode()
        : (pref == Preference::Dark ? Mode::Dark : Mode::Light);

    const bool modeChanged = (target != m_mode) || !qApp->property("themeApplied").toBool();
    if (modeChanged) {
        m_mode = target;
        apply();
        emit changed(m_mode);
    }
    if (prefChanged) {
        emit preferenceChanged(m_pref);
    }
}

void Theme::toggle() { setMode(m_mode == Mode::Dark ? Mode::Light : Mode::Dark); }

void Theme::apply()
{
    // "Fusion" renders identically on X11, Wayland, Windows and macOS, and honours
    // QPalette fully. Set once on initial apply so toggling does not replace the
    // active QStyle mid-signal.
    if (!qApp->property("themeApplied").toBool()) {
        qApp->setStyle(QStyleFactory::create("Fusion"));
    }

    QPalette p;
    if (m_mode == Mode::Dark) {
        const QColor bg(0x1a, 0x1a, 0x1a), panel(0x2b, 0x2b, 0x2b), text(0xf0, 0xf0, 0xf0);
        const QColor disabled(0x80, 0x80, 0x80);
        p = QPalette(panel, bg);
        p.setColor(QPalette::Window, bg);
        p.setColor(QPalette::WindowText, text);
        p.setColor(QPalette::Base, panel);
        p.setColor(QPalette::AlternateBase, bg);
        p.setColor(QPalette::Text, text);
        p.setColor(QPalette::Button, panel);
        p.setColor(QPalette::ButtonText, text);
        p.setColor(QPalette::BrightText, Qt::white);
        p.setColor(QPalette::PlaceholderText, QColor(0x9a, 0x9a, 0x9a));
        p.setColor(QPalette::Highlight, QColor(0x1f, 0x6a, 0xa5));
        p.setColor(QPalette::HighlightedText, Qt::white);
        p.setColor(QPalette::ToolTipBase, panel);
        p.setColor(QPalette::ToolTipText, text);
        p.setColor(QPalette::Disabled, QPalette::WindowText, disabled);
        p.setColor(QPalette::Disabled, QPalette::Text, disabled);
        p.setColor(QPalette::Disabled, QPalette::ButtonText, disabled);
    } else {
        const QColor bg(0xeb, 0xeb, 0xeb), panel(0xf7, 0xf7, 0xf7), base(0xff, 0xff, 0xff), text(0x1a, 0x1a, 0x1a);
        const QColor disabled(0x7a, 0x7a, 0x7a);
        p = QPalette(panel, bg);
        p.setColor(QPalette::Window, bg);
        p.setColor(QPalette::WindowText, text);
        p.setColor(QPalette::Base, base);
        p.setColor(QPalette::AlternateBase, bg);
        p.setColor(QPalette::Text, text);
        p.setColor(QPalette::Button, panel);
        p.setColor(QPalette::ButtonText, text);
        p.setColor(QPalette::BrightText, Qt::white);
        p.setColor(QPalette::PlaceholderText, QColor(0x70, 0x70, 0x70));
        p.setColor(QPalette::Highlight, QColor(0x1f, 0x6a, 0xa5));
        p.setColor(QPalette::HighlightedText, Qt::white);
        p.setColor(QPalette::ToolTipBase, base);
        p.setColor(QPalette::ToolTipText, text);
        p.setColor(QPalette::Disabled, QPalette::WindowText, disabled);
        p.setColor(QPalette::Disabled, QPalette::Text, disabled);
        p.setColor(QPalette::Disabled, QPalette::ButtonText, disabled);
    }
    qApp->setPalette(p);

    qApp->setProperty("themeApplied", true);
}
