#pragma once
#include <QString>
#include <QLocale>
#include <optional>
#include <cstdlib>

namespace Money {

// 1 taka = 100 paisa. Stored as qint64 to avoid floating point drift.
using Paisa = qint64;

inline std::optional<Paisa> parseTaka(const QString& textIn)
{
    const QString text = textIn.trimmed();
    if (text.isEmpty()) return std::nullopt;

    bool negative = false;
    QString s = text;
    if (s.startsWith('-')) { negative = true; s.remove(0, 1); }
    if (s.isEmpty() || s == ".") return std::nullopt;

    const int dot = s.indexOf('.');
    QString whole = dot < 0 ? s : s.left(dot);
    QString frac  = dot < 0 ? QString() : s.mid(dot + 1);
    if (whole.isEmpty()) whole = "0";

    for (QChar c : whole) if (!c.isDigit()) return std::nullopt;
    for (QChar c : frac)  if (!c.isDigit()) return std::nullopt;

    if (frac.size() > 2) frac = frac.left(2);         // Decimal kept more; we round down to paisa
    while (frac.size() < 2) frac += '0';

    bool ok1 = false, ok2 = false;
    const qint64 w = whole.toLongLong(&ok1);
    const qint64 f = frac.toLongLong(&ok2);
    if (!ok1 || !ok2) return std::nullopt;
    if (w > 92233720368547758LL || (w == 92233720368547758LL && f > 7)) {
        return std::nullopt;  // signed qint64 overflow guard
    }

    const Paisa p = w * 100 + f;
    return negative ? -p : p;
}

// Exact text (e.g. "12345.60") – used when writing back to the DB so the
// legacy Python app can still read the same file.
inline QString toTakaString(Paisa p)
{
    const bool neg = p < 0;
    const quint64 mag = neg ? static_cast<quint64>(-(p + 1)) + 1ULL : static_cast<quint64>(p);
    return QString("%1%2.%3").arg(neg ? "-" : "")
                              .arg(mag / 100ULL)
                              .arg(mag % 100ULL, 2, 10, QChar('0'));
}

// Compact display matching the Python "M" / "K" logic.
inline QString toCompact(Paisa p)
{
    const double taka = static_cast<double>(p) / 100.0;
    if (taka >= 1'000'000.0) return QString::number(taka / 1'000'000.0, 'f', 2) + " M";
    if (taka >= 1'000.0)     return QString::number(taka / 1'000.0, 'f', 2) + " K";
    return toTakaString(p);
}

} // namespace Money
