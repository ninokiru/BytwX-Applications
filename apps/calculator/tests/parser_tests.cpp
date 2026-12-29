// Unit tests for the calculator expression parser (TESTING.md — unit level).
#include <QTest>
#include <cmath>

#include "../src/parser.h"

using namespace BytwX;

class ParserTests : public QObject {
    Q_OBJECT

private slots:
    void basic_arithmetic() {
        QString err;
        QCOMPARE(ExprParser::evaluate("2+3*4", &err), 14.0);
        QCOMPARE(ExprParser::evaluate("(2+3)*4", &err), 20.0);
        QCOMPARE(ExprParser::evaluate("10/4", &err), 2.5);
        QCOMPARE(ExprParser::evaluate("2^3^2", &err), 512.0); // right-assoc
        QCOMPARE(ExprParser::evaluate("7%3", &err), 1.0);
        QCOMPARE(ExprParser::evaluate("-5+2", &err), -3.0);
    }

    void functions_and_constants() {
        QString err;
        QVERIFY(std::abs(*ExprParser::evaluate("sqrt(9)", &err) - 3.0) < 1e-9);
        QVERIFY(std::abs(*ExprParser::evaluate("sin(0)", &err)) < 1e-9);
        QVERIFY(std::abs(*ExprParser::evaluate("log(100)", &err) - 2.0) < 1e-9);
        QVERIFY(std::abs(*ExprParser::evaluate("ln(e)", &err) - 1.0) < 1e-9);
        QVERIFY(std::abs(*ExprParser::evaluate("abs(-7)", &err) - 7.0) < 1e-9);
        QVERIFY(std::abs(*ExprParser::evaluate("2*pi", &err) - 6.2831853) < 1e-6);
    }

    void typed_errors_not_nan() {
        QString err;
        QVERIFY(!ExprParser::evaluate("5/0", &err).has_value());
        QCOMPARE(err, QString("Cannot divide by zero"));
        QVERIFY(!ExprParser::evaluate("2+", &err).has_value());
        QVERIFY(!ExprParser::evaluate("(2+3", &err).has_value());
        QVERIFY(!ExprParser::evaluate("sqrt(-4)", &err).has_value());
        QVERIFY(!ExprParser::evaluate("", &err).has_value());
        QVERIFY(!ExprParser::evaluate("hello", &err).has_value());
    }
};

QTEST_MAIN(ParserTests)
#include "parser_tests.moc"
