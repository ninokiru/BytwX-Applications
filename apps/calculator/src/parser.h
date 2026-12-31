#pragma once

// BytwX Calculator expression parser (M5.9 / M1.4 §9).
// Recursive-descent parser over +, -, *, /, %, ^, unary minus, parentheses,
// constants (pi, e) and common functions (sqrt, sin, cos, tan, log, ln, abs).
// Division by zero and malformed input yield typed errors — never NaN leaks.

#include <QString>
#include <optional>

namespace BytwX {

class ExprParser {
public:
    // Returns the value, or an error message (user-facing, Vietnamese-safe).
    static std::optional<double> evaluate(const QString& expression, QString* error);

private:
    explicit ExprParser(const QString& s);
    double parseExpression();
    double parseTerm();
    double parsePower();
    double parseFactor();
    double parseAtom();
    void skipSpaces();
    bool match(QChar c);
    QChar peek() const;
    [[noreturn]] void fail(const QString& message);

    const QString& m_src;
    int m_pos = 0;
    int m_depth = 0; // recursion depth guard (parseExpression — declared
                     // here; used but missing before, caught by CI build)
    QString* m_error;
    double m_result = 0.0;
};

} // namespace BytwX
