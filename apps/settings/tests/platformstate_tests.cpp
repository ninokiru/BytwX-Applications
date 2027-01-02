// Unit tests for the Settings platform state (TESTING.md — unit level).
// clearSavedData() is fully testable offline: XDG state/cache dirs are
// pointed at a QTemporaryDir and the real removal path runs. Daemon reads
// degrade to honest empty values when no session bus/daemons exist.
#include <QTest>
#include <QTemporaryDir>
#include <QFile>
#include <QDir>

#include "../src/platformstate.h"

using namespace BytwX;

class PlatformStateTests : public QObject {
    Q_OBJECT

    QTemporaryDir m_root;

private slots:
    void initTestCase() {
        QVERIFY(m_root.isValid());
    }

    void clear_saved_data_removes_state_and_cache() {
        // Point XDG dirs at the temp tree; the helpers read them per call.
        const QString stateHome = m_root.filePath("state");
        const QString cacheHome = m_root.filePath("cache");
        QDir().mkpath(stateHome + "/bytwx");
        QDir().mkpath(cacheHome + "/bytwx");
        QVERIFY(QFile(stateHome + "/bytwx/notifications").open(QIODevice::WriteOnly));
        QVERIFY(QFile(cacheHome + "/bytwx/thumbs").open(QIODevice::WriteOnly));
        qputenv("XDG_STATE_HOME", stateHome.toUtf8());
        qputenv("XDG_CACHE_HOME", cacheHome.toUtf8());

        PlatformState s;
        const QString report = s.clearSavedData();
        QVERIFY(report.contains(QStringLiteral("state")));
        QVERIFY(report.contains(QStringLiteral("cache")));
        QVERIFY(!QDir(stateHome + "/bytwx").exists());
        QVERIFY(!QDir(cacheHome + "/bytwx").exists());
    }

    void clear_saved_data_reports_when_empty() {
        const QString stateHome = m_root.filePath("empty-state");
        const QString cacheHome = m_root.filePath("empty-cache");
        QDir().mkpath(stateHome);
        QDir().mkpath(cacheHome);
        qputenv("XDG_STATE_HOME", stateHome.toUtf8());
        qputenv("XDG_CACHE_HOME", cacheHome.toUtf8());

        PlatformState s;
        QCOMPARE(s.clearSavedData(), QStringLiteral("nothing to clear"));
    }

    void clear_saved_data_is_repeatable() {
        const QString stateHome = m_root.filePath("rep-state");
        const QString cacheHome = m_root.filePath("rep-cache");
        qputenv("XDG_STATE_HOME", stateHome.toUtf8());
        qputenv("XDG_CACHE_HOME", cacheHome.toUtf8());
        QDir().mkpath(stateHome + "/bytwx");

        PlatformState s;
        QVERIFY(s.clearSavedData().contains(QStringLiteral("state")));
        // Second run: the dirs are already gone.
        QCOMPARE(s.clearSavedData(), QStringLiteral("nothing to clear"));
    }

    void daemon_absent_states_are_honest() {
        // No BytwX daemons on the test bus: properties keep their initial
        // values (100% battery / "NotPresent" / 80% brightness — the
        // documented honest defaults) and never crash.
        PlatformState s;
        QVERIFY(!s.daemonsConnected());
        QCOMPARE(s.batteryPercent(), 100);
        QCOMPARE(s.batteryStatus(), QStringLiteral("NotPresent"));
        QCOMPARE(s.brightness(), 80);
        QVERIFY(!s.hasBacklight());
        QVERIFY(!s.bluetoothAvailable());
    }

    void setting_falls_back_without_daemon() {
        PlatformState s;
        const QVariant v = s.setting(QStringLiteral("theme"), QStringLiteral("dark"));
        QCOMPARE(v.toString(), QStringLiteral("dark"));
    }

    void set_brightness_is_noop_without_daemon() {
        PlatformState s;
        s.setBrightness(50); // must not crash, must not throw
        QVERIFY(true);
    }
};

QTEST_MAIN(PlatformStateTests)
#include "platformstate_tests.moc"
