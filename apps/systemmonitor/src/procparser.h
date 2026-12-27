#pragma once

// BytwX System Monitor core (M5.4): process list from /proc (real reads).
// Pure parsing functions are unit-testable with injected content.

#include <QString>
#include <QVector>

namespace BytwX {

struct ProcessInfo {
    int pid = 0;
    int parentPid = 0;
    QString name;
    QString state;        // R/S/D/Z...
    long rssKb = 0;       // from /proc/<pid>/statm (resident pages * page size)
    double cpuPercent = 0.0;
    QString user;         // uid -> name via getpwuid (real lookup)
};

/// Parse one /proc/<pid>/stat line. Handles the comm field with spaces and
/// parentheses (real kernel format).
bool parseProcStat(const QString& line, int* pid, QString* comm, QString* state, int* ppid);

/// Parse /proc/<pid>/statm first field into RSS KiB.
long parseStatmRssKb(const QString& statmLine, long pageSizeKb);

/// Aggregate CPU jiffies from /proc/stat aggregate line (for delta).
qulonglong parseCpuTotalJiffies(const QString& statLine);

} // namespace BytwX
