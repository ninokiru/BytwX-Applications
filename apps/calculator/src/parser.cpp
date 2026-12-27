#include "parser.h"

#include <QChar>
#include <cmath>
#include <QtGlobal>

namespace BytwX {

std::optional<double> ExprParser::evaluate(const QString& expression, QString* error) {
    QString trimmed = expression;
    trimmed.remove(QLatin1Char(' '));
    if (trimmed.isEmpty()) {
        if (error) *error = QStringLiteral("Biểu thức trống");
        return std::nullopt;
    }
    ExprParser parser(trimmed);
    parser.m_error = error;
    try {
        const double value = parser.parseExpression();
        parser.skipSpaces();
        if (parser.m_pos != trimmed.size()) {
            parser.fail(QStringLiteral("Ký tự không hợp lệ"));
        }
        if (!std::isfinite(value)) {
            parser.fail(QStringLiteral("Kết quả không xác định"));
        }
        parser.m_result = value;
    } catch (const QString&) {
        return std::nullopt;
    }
    return parser.m_result;
}

ExprParser::ExprParser(const QString& s)
    : m_src(s) {}

void ExprParser::skipSpaces() {
    while (m_pos < m_src.size() && m_src.at(m_pos).isSpace()) {
        ++m_pos;
    }
}

QChar ExprParser::peek() const {
    return m_pos < m_src.size() ? m_src.at(m_pos) : QChar();
}

bool ExprParser::match(QChar c) {
    skipSpaces();
    if (peek() == c) {
        ++m_pos;
        return true;
    }
    return false;
}

[[noreturn]] void ExprParser::fail(const QString& message) {
    if (m_error && m_error->isEmpty()) {
        *m_error = message;
    }
    throw QString{};
}

double ExprParser::parseExpression() {
    double value = parseTerm();
    for (;;) {
        skipSpaces();
        if (match(QLatin1Char('+'))) {
            value += parseTerm();
        } else if (match(QLatin1Char('-'))) {
            value -= parseTerm();
        } else {
            return value;
        }
    }
}

double ExprParser::parseTerm() {
    double value = parsePower();
    for (;;) {
        skipSpaces();
        if (match(QLatin1Char('*'))) {
            value *= parsePower();
        } else if (match(QLatin1Char('/'))) {
            const double divisor = parsePower();
            if (divisor == 0.0) {
                fail(QStringLiteral("Không thể chia cho 0"));
            }
            value /= divisor;
        } else if (match(QLatin1Char('%'))) {
            const double divisor = parsePower();
            if (divisor == 0.0) {
                fail(QStringLiteral("Không thể chia cho 0"));
            }
            value = std::fmod(value, divisor);
        } else {
            return value;
        }
    }
}

double ExprParser::parsePower() {
    const double base = parseFactor();
    skipSpaces();
    if (match(QLatin1Char('^'))) {
        const double exponent = parsePower(); // right-associative
        return std::pow(base, exponent);
    }
    return base;
}

double ExprParser::parseFactor() {
    skipSpaces();
    if (match(QLatin1Char('-'))) {
        return -parseFactor();
    }
    if (match(QLatin1Char('+'))) {
        return parseFactor();
    }
    return parseAtom();
}

double ExprParser::parseAtom() {
    skipSpaces();
    if (match(QLatin1Char('('))) {
        const double value = parseExpression();
        if (!match(QLatin1Char(')'))) {
            fail(QStringLiteral("Thiếu dấu đóng ngoặc"));
        }
        return value;
    }

    // Number (decimal point; comma normalized upstream).
    const int start = m_pos;
    while (m_pos < m_src.size() && (m_src.at(m_pos).isDigit() || m_src.at(m_pos) == QLatin1Char('.'))) {
        ++m_pos;
    }
    if (m_pos > start) {
        bool ok = false;
        const double value = m_src.mid(start, m_pos - start).toDouble(&ok);
        if (!ok) {
            fail(QStringLiteral("Số không hợp lệ"));
        }
        return value;
    }

    // Identifier: constants and functions.
    const int idStart = m_pos;
    while (m_pos < m_src.size() && m_src.at(m_pos).isLetter()) {
        ++m_pos;
    }
    const QString id = m_src.mid(idStart, m_pos - idStart).toLower();
    if (id == QStringLiteral("pi")) {
        return std::acos(-1.0);
    }
    if (id == QStringLiteral("e")) {
        return std::exp(1.0);
    }
    if (id == QStringLiteral("sqrt") || id == QStringLiteral("sin") || id == QStringLiteral("cos")
        || id == QStringLiteral("tan") || id == QStringLiteral("log") || id == QStringLiteral("ln")
        || id == QStringLiteral("abs")) {
        if (!match(QLatin1Char('('))) {
            fail(QStringLiteral("Hàm cần ngoặc"));
        }
        const double arg = parseExpression();
        if (!match(QLatin1Char(')'))) {
            fail(QStringLiteral("Thiếu dấu đóng ngoặc"));
        }
        if (id == QStringLiteral("sqrt")) {
            if (arg < 0) fail(QStringLiteral("Căn của số âm"));
            return std::sqrt(arg);
        }
        if (id == QStringLiteral("sin")) return std::sin(arg);
        if (id == QStringLiteral("cos")) return std::cos(arg);
        if (id == QStringLiteral("tan")) return std::tan(arg);
        if (id == QStringLiteral("log")) {
            if (arg <= 0) fail(QStringLiteral("Log cần số dương"));
            return std::log10(arg);
        }
        if (id == QStringLiteral("ln")) {
            if (arg <= 0) fail(QStringLiteral("Ln cần số dương"));
            return std::log(arg);
        }
        return std::fabs(arg); // abs
    }

    fail(QStringLiteral("Không hiểu biểu thức"));
}

} // namespace BytwX
