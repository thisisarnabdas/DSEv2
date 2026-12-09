#pragma once
#include <QString>

namespace CardValidator {

inline QString normalizeDigits(const QString& input)
{
    QString out;
    out.reserve(input.size());
    for (QChar c : input) {
        if (c == QLatin1Char(' ') || c == QLatin1Char('-')) continue;
        out.append(c);
    }
    return out;
}

inline bool isValidLuhn(const QString& input)
{
    const QString digits = normalizeDigits(input.trimmed());
    const int n = digits.size();
    if (n < 13 || n > 19) return false;

    bool allZero = true;
    int sum = 0;
    bool doubleDigit = false;
    for (int i = n - 1; i >= 0; --i) {
        const ushort ch = digits[i].unicode();
        if (ch < '0' || ch > '9') return false;
        int d = ch - '0';
        if (d != 0) allZero = false;
        if (doubleDigit) {
            d *= 2;
            if (d > 9) d -= 9;
        }
        sum += d;
        doubleDigit = !doubleDigit;
    }
    if (allZero) return false;
    return (sum % 10) == 0;
}

inline QString cardBrand(const QString& input)
{
    const QString digits = normalizeDigits(input.trimmed());
    if (digits.startsWith(QLatin1Char('4'))) return QStringLiteral("Visa");
    if (digits.size() >= 2) {
        const int p2 = digits.left(2).toInt();
        if (p2 >= 51 && p2 <= 55) return QStringLiteral("Mastercard");
        if (p2 == 34 || p2 == 37) return QStringLiteral("Amex");
        if (p2 == 65) return QStringLiteral("Discover");
    }
    if (digits.size() >= 4) {
        const int p4 = digits.left(4).toInt();
        if (p4 >= 2221 && p4 <= 2720) return QStringLiteral("Mastercard");
        if (p4 == 6011) return QStringLiteral("Discover");
    }
    return QStringLiteral("Card");
}

inline QString maskCard(const QString& input)
{
    const QString digits = normalizeDigits(input.trimmed());
    if (digits.size() < 4) return QString();
    return QString("%1 **** %2").arg(cardBrand(digits), digits.right(4));
}

} // namespace CardValidator
