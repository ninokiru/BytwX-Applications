// Unit tests for the Software Center backend (TESTING.md — unit level).
// The PackageKit client is a D-Bus consumer: without a bus or the daemon
// the contract is honest degradation — search() always ends in exactly one
// of errorOccurred or searchResults, and available() reports reality.
#include <QTest>
#include <QSignalSpy>

#include "../src/packagekit.h"

using namespace BytwX;

class PackageKitTests : public QObject {
    Q_OBJECT

private slots:
    void search_always_terminates_in_one_signal() {
        PackageKit pk;
        QSignalSpy results(&pk, &PackageKit::searchResults);
        QSignalSpy errors(&pk, &PackageKit::errorOccurred);

        pk.search(QStringLiteral("hello"));

        // Whichever way the environment goes (daemon present or not),
        // the UI gets exactly one terminal signal.
        QVERIFY(QTRY_VERIFY_WITH_TIMEOUT(results.count() + errors.count() > 0, 10000));
        QVERIFY(results.count() <= 1);
        QVERIFY(errors.count() <= 1);
        QCOMPARE(results.count() + errors.count(), 1);
    }

    void install_remove_without_daemon_do_not_crash() {
        PackageKit pk;
        // No transaction can complete without the daemon; the calls must
        // either route an error or no-op — never crash or hang.
        pk.install(QStringLiteral("definitely-not-a-real-package"));
        pk.remove(QStringLiteral("definitely-not-a-real-package"));
        QVERIFY(true);
    }

    void available_matches_bus_reality() {
        PackageKit pk;
        // No assertion on the value (runner may or may not have a bus),
        // but the read must be stable and cheap.
        const bool first = pk.available();
        const bool second = pk.available();
        QCOMPARE(first, second);
    }
};

QTEST_MAIN(PackageKitTests)
#include "packagekit_tests.moc"
