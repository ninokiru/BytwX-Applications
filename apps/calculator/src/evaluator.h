#pragma once

// QML bridge for the expression parser — typed result map {value, error}.
#include "parser.h" // same directory (../parser.h never resolved — CI verified)
#include <QObject>
#include <QString>
#include <QVariantMap>

namespace BytwX {

class Evaluator : public QObject {
    Q_OBJECT
public:
    Q_INVOKABLE QVariantMap evaluate(const QString& expression) const {
        QString error;
        QVariantMap out;
        const auto value = ExprParser::evaluate(expression, &error);
        out.insert(QStringLiteral("error"), value ? QString() : error);
        out.insert(QStringLiteral("value"), value.value_or(0.0));
        out.insert(QStringLiteral("hasValue"), value.has_value());
        return out;
    }
};

} // namespace BytwX
