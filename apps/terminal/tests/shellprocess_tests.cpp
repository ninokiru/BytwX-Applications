// Unit tests for the Terminal shell process (TESTING.md — unit level).
// Drives the real $SHELL (or /bin/bash fallback) and checks the output
// stream reaches outputReady. No shell string is composed by the app —
// input goes to the shell's stdin verbatim.
#include <QTest>
#include <QSignalSpy>
#include <QStandardPaths>

#include "../src/shellprocess.h"

using namespace BytwX;

class ShellProcessTests : public QObject {
    Q_OBJECT

private slots:
    void init() {
        if (QStandardPaths::findExecutable(QStringLiteral("bash")).isEmpty()
            && QStandardPaths::findExecutable(QStringLiteral("sh")).isEmpty()) {
            QSKIP("no shell available on this runner");
        }
    }

    static bool spyContains(const QSignalSpy& spy, const QString& needle) {
        for (const auto& call : spy) {
            if (call.first().toString().contains(needle)) return true;
        }
        return false;
    }

    void start_write_output_terminate() {
        ShellProcess p;
        QSignalSpy out(&p, &ShellProcess::outputReady);
        QSignalSpy running(&p, &ShellProcess::runningChanged);

        p.start();
        QCOMPARE(p.running(), true);
        QVERIFY(running.count() >= 1);

        p.write(QStringLiteral("echo hi-bytwx"));
        QVERIFY(QTRY_VERIFY_WITH_TIMEOUT(spyContains(out, QStringLiteral("hi-bytwx")), 10000));

        p.terminate();
        QVERIFY(QTRY_VERIFY_WITH_TIMEOUT(!p.running(), 10000));
        QVERIFY(!out.isEmpty());
        QVERIFY(spyContains(out, QStringLiteral("[process exited:")));
    }

    void write_before_start_is_safe() {
        ShellProcess p;
        p.write(QStringLiteral("never-started")); // must not crash
        QCOMPARE(p.running(), false);
    }

    void double_start_is_guarded() {
        ShellProcess p;
        p.start();
        QVERIFY(p.running());
        QSignalSpy running(&p, &ShellProcess::runningChanged);
        p.start(); // second call while running: ignored
        QCOMPARE(running.count(), 0);
        p.terminate();
        QVERIFY(QTRY_VERIFY_WITH_TIMEOUT(!p.running(), 10000));
    }

    void terminate_before_start_is_safe() {
        ShellProcess p;
        p.terminate(); // must not crash
        QVERIFY(!p.running());
    }
};

QTEST_MAIN(ShellProcessTests)
#include "shellprocess_tests.moc"
