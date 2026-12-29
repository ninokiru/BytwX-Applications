#pragma once

// BytwX Archive Manager core (M5.7): create/extract tar.* and zip via the
// system tools with FIXED argument arrays (SECURITY.md §5 — no composed
// shell strings). Paths come from file dialogs and are passed as arguments.
#include <QProcess>
#include <QObject>

namespace BytwX {

class Archives : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit Archives(QObject* parent = nullptr) : QObject(parent) {
        connect(&m_proc, &QProcess::finished, this, [this](int code, QProcess::ExitStatus) {
            m_busy = false;
            emit busyChanged();
            emit finished(code == 0, m_proc.readAllStandardError().trimmed());
        });
    }

    [[nodiscard]] bool busy() const { return m_busy; }

    Q_INVOKABLE void createZip(const QString& archivePath, const QStringList& paths) {
        run(QStringLiteral("zip"), QStringList() << QStringLiteral("-r") << archivePath << paths);
    }

    Q_INVOKABLE void createTarGz(const QString& archivePath, const QStringList& paths) {
        run(QStringLiteral("tar"), QStringList() << QStringLiteral("-czf") << archivePath << paths);
    }

    Q_INVOKABLE void extract(const QString& archivePath, const QString& destDir) {
        if (archivePath.endsWith(QStringLiteral(".zip"))) {
            run(QStringLiteral("unzip"), QStringList() << QStringLiteral("-o") << archivePath
                                                       << QStringLiteral("-d") << destDir);
        } else {
            run(QStringLiteral("tar"), QStringList() << QStringLiteral("-xf") << archivePath
                                                     << QStringLiteral("-C") << destDir);
        }
    }

signals:
    void busyChanged();
    void finished(bool ok, const QString& errorText);

private:
    void run(const QString& program, const QStringList& arguments) {
        if (m_busy) return;
        m_proc.start(program, arguments);
        if (m_proc.error() == QProcess::FailedToStart) {
            emit finished(false, QStringLiteral("Tool not found: ") + program);
            return;
        }
        m_busy = true;
        emit busyChanged();
    }

    QProcess m_proc;
    bool m_busy = false;
};

} // namespace BytwX
