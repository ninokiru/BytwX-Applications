#pragma once

// BytwX Terminal core (M5.3): runs $SHELL via QProcess, streaming output to
// QML. Input is passed as one command line (user-typed) — executed by the
// shell itself, which is the terminal contract; BytwX composes no arguments.
#include <QProcess>
#include <QObject>
#include <QStringList>
#include <QTimer>

namespace BytwX {

class ShellProcess : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool running READ running NOTIFY runningChanged)

public:
    explicit ShellProcess(QObject* parent = nullptr) : QObject(parent) {
        connect(&m_proc, &QProcess::readyReadStandardOutput, this, [this] {
            emit outputReady(QString::fromUtf8(m_proc.readAllStandardOutput()));
        });
        connect(&m_proc, &QProcess::readyReadStandardError, this, [this] {
            emit outputReady(QString::fromUtf8(m_proc.readAllStandardError()));
        });
        connect(&m_proc, &QProcess::finished, this, [this](int code, QProcess::ExitStatus) {
            m_running = false;
            emit runningChanged();
            emit outputReady(QStringLiteral("[process exited: %1]\n").arg(code));
        });
    }

    [[nodiscard]] bool running() const { return m_running; }

    Q_INVOKABLE void start() {
        if (m_running) return;
        const QString shell = qEnvironmentVariable("SHELL", "/bin/bash");
        m_proc.setProgram(shell);
        m_proc.setArguments(QStringList() << QStringLiteral("-i"));
        m_proc.setProcessChannelMode(QProcess::MergedChannels);
        m_proc.start();
        m_running = true;
        emit runningChanged();
    }

    Q_INVOKABLE void write(const QString& line) {
        if (!m_running) return;
        m_proc.write((line + QStringLiteral("\n")).toUtf8());
    }

    // Polite stop first (SIGTERM); interactive shells ignore SIGTERM, so a
    // hard kill follows if the process is still alive after a grace period.
    Q_INVOKABLE void terminate() {
        if (!m_running) return;
        m_proc.terminate();
        QTimer::singleShot(1000, this, [this] {
            if (m_running && m_proc.state() != QProcess::NotRunning) {
                m_proc.kill();
            }
        });
    }

signals:
    void outputReady(const QString& text);
    void runningChanged();

private:
    QProcess m_proc;
    bool m_running = false;
};

} // namespace BytwX
