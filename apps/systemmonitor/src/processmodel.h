#pragma once

// BytwX System Monitor process model (M5.4): scans /proc, computes CPU
// deltas, exposes a list model, and can terminate the caller's own processes
// (SIGTERM — same-user only, kernel enforces; no Polkit needed for own procs).

#include <QAbstractListModel>
#include <QFileSystemWatcher>
#include <QObject>

#include "procparser.h"

namespace BytwX {

class ProcessModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(double cpuPercent READ cpuPercent NOTIFY statsChanged)
    Q_PROPERTY(long memUsedKb READ memUsedKb NOTIFY statsChanged)
    Q_PROPERTY(long memTotalKb READ memTotalKb NOTIFY statsChanged)

public:
    enum Roles { PidRole = Qt::UserRole + 1, NameRole, StateRole, RssRole, CpuRole };

    explicit ProcessModel(QObject* parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    [[nodiscard]] int count() const { return static_cast<int>(m_processes.size()); }
    [[nodiscard]] double cpuPercent() const { return m_cpuPercent; }
    [[nodiscard]] long memUsedKb() const { return m_memTotalKb - m_memAvailableKb; }
    [[nodiscard]] long memTotalKb() const { return m_memTotalKb; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void terminate(int pid);

signals:
    void countChanged();
    void statsChanged();

private:
    void sampleCpu();
    void readMemory();

    QVector<ProcessInfo> m_processes;
    qulonglong m_prevCpuJiffies = 0;
    double m_cpuPercent = 0.0;
    long m_memTotalKb = 0;
    long m_memAvailableKb = 0;
};

} // namespace BytwX
