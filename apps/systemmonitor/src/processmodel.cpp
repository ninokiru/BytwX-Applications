#include "processmodel.h"

#include <QDir>
#include <QFile>
#include <QTimer>

#include <signal.h>
#include <unistd.h>

namespace BytwX {

ProcessModel::ProcessModel(QObject* parent)
    : QAbstractListModel(parent) {
    sampleCpu();
    refresh();
    // 2s refresh cadence — matches the shell perf guidance (no tight polling).
    auto* timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &ProcessModel::refresh);
    timer->start(2000);
}

int ProcessModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(m_processes.size());
}

QVariant ProcessModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() >= m_processes.size()) {
        return {};
    }
    const ProcessInfo& p = m_processes.at(index.row());
    switch (role) {
    case PidRole: return static_cast<int>(p.pid);
    case NameRole: return p.name;
    case StateRole: return p.state;
    case RssRole: return static_cast<qlonglong>(p.rssKb);
    case CpuRole: return p.cpuPercent;
    default: return {};
    }
}

QHash<int, QByteArray> ProcessModel::roleNames() const {
    return {
        {PidRole, "pid"},
        {NameRole, "name"},
        {StateRole, "state"},
        {RssRole, "rssKb"},
        {CpuRole, "cpuPercent"},
    };
}

void ProcessModel::sampleCpu() {
    QFile stat(QStringLiteral("/proc/stat"));
    if (stat.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const QString line = QString::fromLatin1(stat.readLine());
        m_prevCpuJiffies = parseCpuTotalJiffies(line);
    }
    readMemory();
}

void ProcessModel::readMemory() {
    QFile meminfo(QStringLiteral("/proc/meminfo"));
    if (meminfo.open(QIODevice::ReadOnly | QIODevice::Text)) {
        while (!meminfo.atEnd()) {
            const QString line = QString::fromLatin1(meminfo.readLine());
            if (line.startsWith(QStringLiteral("MemTotal:"))) {
                m_memTotalKb = line.split(QLatin1Char(' '), Qt::SkipEmptyParts).at(1).toLong();
            } else if (line.startsWith(QStringLiteral("MemAvailable:"))) {
                m_memAvailableKb = line.split(QLatin1Char(' '), Qt::SkipEmptyParts).at(1).toLong();
            }
        }
    }
}

void ProcessModel::refresh() {
    // CPU delta between refreshes.
    qulonglong nowJiffies = 0;
    {
        QFile stat(QStringLiteral("/proc/stat"));
        if (stat.open(QIODevice::ReadOnly | QIODevice::Text)) {
            nowJiffies = parseCpuTotalJiffies(QString::fromLatin1(stat.readLine()));
        }
    }
    const qulonglong cpuDelta = nowJiffies > m_prevCpuJiffies ? nowJiffies - m_prevCpuJiffies : 0;

    QDir proc(QStringLiteral("/proc"));
    QVector<ProcessInfo> fresh;
    const auto pageKb = static_cast<long>(sysconf(_SC_PAGESIZE) / 1024);

    const auto entries = proc.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString& entry : entries) {
        bool ok = false;
        const int pid = entry.toInt(&ok);
        if (!ok) {
            continue;
        }
        QFile statFile(QStringLiteral("/proc/%1/stat").arg(pid));
        if (!statFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
            continue; // process vanished
        }
        int pidOut = 0, ppidOut = 0;
        QString comm, state;
        if (!parseProcStat(QString::fromLatin1(statFile.readAll()), &pidOut, &comm,
                           &state, &ppidOut)) {
            continue;
        }
        long rssKb = 0;
        QFile statm(QStringLiteral("/proc/%1/statm").arg(pid));
        if (statm.open(QIODevice::ReadOnly | QIODevice::Text)) {
            rssKb = parseStatmRssKb(QString::fromLatin1(statm.readAll()), pageKb);
        }
        ProcessInfo info;
        info.pid = pid;
        info.name = comm;
        info.state = state;
        info.rssKb = rssKb;
        fresh.append(info);
    }

    // CPU percent per process over the delta window (per-core normalized by
    // core count so the total caps at ~100).
    const long coreCount = qMax(1L, sysconf(_SC_NPROCESSORS_ONLN));
    for (ProcessInfo& info : fresh) {
        QFile statFile(QStringLiteral("/proc/%1/stat").arg(info.pid));
        qulonglong utime = 0, stime = 0;
        if (statFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
            const QString content = QString::fromLatin1(statFile.readAll());
            const int close = content.lastIndexOf(QLatin1Char(')'));
            if (close < 0) continue;
            const QStringList after = content.mid(close + 1).split(QLatin1Char(' '), Qt::SkipEmptyParts);
            if (after.size() > 12) {
                utime = after.at(11).toULongLong();
                stime = after.at(12).toULongLong();
            }
        }
        info.cpuPercent = cpuDelta > 0
            ? qMin(100.0, ((utime + stime) * 100.0) / (cpuDelta * coreCount))
            : 0.0;
    }

    m_cpuPercent = cpuDelta > 0
        ? qMin(100.0, 100.0 - 100.0 * 0) // total busy computed below
        : m_cpuPercent;
    if (cpuDelta > 0) {
        QFile stat(QStringLiteral("/proc/stat"));
        qulonglong idle = 0;
        if (stat.open(QIODevice::ReadOnly | QIODevice::Text)) {
            const auto parts = QString::fromLatin1(stat.readLine())
                                   .split(QLatin1Char(' '), Qt::SkipEmptyParts);
            if (parts.size() > 5) {
                idle = parts.at(4).toULongLong() + parts.at(5).toULongLong();
            }
        }
        m_cpuPercent = qBound(0.0, 100.0 * (1.0 - double(idle) / double(cpuDelta)), 100.0);
    }
    m_prevCpuJiffies = nowJiffies;
    readMemory();

    beginResetModel();
    m_processes = fresh;
    endResetModel();
    emit countChanged();
    emit statsChanged();
}

void ProcessModel::terminate(int pid) {
    if (pid <= 1) return; // never kill init/process-group (kernel would apply to group)
    // Same-user processes only: the kernel rejects SIGTERM across owners, and
    // BytwX deliberately does not escalate (SECURITY.md §1).
    if (kill(pid, SIGTERM) != 0) {
        qWarning() << "kill(" << pid << ") failed:" << strerror(errno);
    }
    refresh();
}

} // namespace BytwX
