// Unit tests for the Media Controls MPRIS client (TESTING.md — unit level).
// Without a session bus (or with no players) the client must degrade
// honestly: empty player list, empty info map, no crash, stable refresh.
#include <QTest>
#include <QSignalSpy>

#include "../src/mpris.h"

using namespace BytwX;

class MprisTests : public QObject {
    Q_OBJECT

private slots:
    void players_list_is_prefix_filtered() {
        MprisClient m;
        const QStringList players = m.players();
        for (const QString& name : players) {
            // Anything surfaced must be a real MPRIS bus name.
            QVERIFY2(name.startsWith(QStringLiteral("org.mpris.MediaPlayer2.")),
                     qPrintable(QStringLiteral("bad bus name: ") + name));
        }
    }

    void refresh_is_idempotent_and_stable() {
        MprisClient m;
        QSignalSpy changed(&m, &MprisClient::playersChanged);
        const QStringList before = m.players();
        m.refresh();
        m.refresh();
        QCOMPARE(m.players(), before);
        // With a stable environment, no spurious change signals beyond the
        // constructor's initial population.
        QVERIFY(changed.count() <= 1);
    }

    void player_info_without_player_is_empty() {
        MprisClient m;
        const QVariantMap info = m.playerInfo(QStringLiteral("org.mpris.MediaPlayer2.nonexistent"));
        QVERIFY(info.isEmpty() || info.value(QStringLiteral("identity")).isNull());
    }

    void empty_service_name_is_handled() {
        MprisClient m;
        const QVariantMap info = m.playerInfo(QString());
        QVERIFY(info.isEmpty() || info.value(QStringLiteral("identity")).isNull());
    }
};

QTEST_MAIN(MprisTests)
#include "mpris_tests.moc"
