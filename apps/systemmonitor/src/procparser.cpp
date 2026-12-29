#include "procparser.h"

#include <QDir>

namespace BytwX {

bool parseProcStat(const QString& line, int* pid, QString* comm, QString* state, int* ppid) {
    // Format: pid (comm) state ppid ...
    const int open = line.indexOf(QLatin1Char('('));
    const int close = line.lastIndexOf(QLatin1Char(')'));
    if (open <= 0 || close <= open) {
        return false;
    }
    bool pidOk = false;
    const int pidValue = line.left(open).trimmed().toInt(&pidOk);
    if (!pidOk) {
        return false;
    }
    const QString commValue = line.mid(open + 1, close - open - 1);
    const QStringList after = line.mid(close + 1).split(QLatin1Char(' '),
                                                        Qt::SkipEmptyParts);
    if (after.size() < 2) {
        return false;
    }
    if (pid) *pid = pidValue;
    if (comm) *comm = commValue;
    if (state) *state = after.at(0);
    if (ppid) *ppid = after.at(1).toInt();
    return true;
}

long parseStatmRssKb(const QString& statmLine, long pageSizeKb) {
    const auto fields = statmLine.trimmed().split(QLatin1Char(' '), Qt::SkipEmptyParts);
    if (fields.size() < 2) return 0; // field 1 = resident set (not field 0 = total)
    bool ok = false;
    const long pages = fields.at(1).toLong(&ok);
    return ok ? pages * pageSizeKb : 0;
}

qulonglong parseCpuTotalJiffies(const QString& statLine) {
    qulonglong sum = 0;
    const auto parts = statLine.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    for (int i = 1; i < parts.size(); ++i) {
        sum += parts.at(i).toULongLong();
    }
    return sum;
}

} // namespace BytwX
