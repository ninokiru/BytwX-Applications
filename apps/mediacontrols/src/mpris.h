#pragma once

// BytwX Media Controls (M5.10): MPRIS client — lists players on the session
// bus, exposes play/pause/next/previous and position metadata. Real D-Bus;
// no player ships with BytwX (uses whatever is installed).

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QObject>
#include <QStringList>
#include <QVariant>

namespace BytwX {

class MprisClient : public QObject {
    Q_OBJECT
    Q_PROPERTY(QStringList players READ players NOTIFY playersChanged)

public:
    explicit MprisClient(QObject* parent = nullptr) : QObject(parent) {
        refresh();
    }

    [[nodiscard]] QStringList players() const { return m_players; }

    Q_INVOKABLE void refresh() {
        QStringList found;
        const QStringList names = QDBusConnection::sessionBus()
                                      .interface()->registeredServiceNames().value();
        for (const QString& name : names) {
            if (name.startsWith(QStringLiteral("org.mpris.MediaPlayer2."))) {
                found << name;
            }
        }
        if (found != m_players) {
            m_players = found;
            emit playersChanged();
        }
    }

    Q_INVOKABLE QVariantMap playerInfo(const QString& service) const {
        QDBusInterface player(service, QStringLiteral("/org/mpris/MediaPlayer2"),
                              QStringLiteral("org.mpris.MediaPlayer2"),
                              QDBusConnection::sessionBus());
        if (!player.isValid()) return {};
        QVariantMap out;
        out.insert(QStringLiteral("identity"), player.property("Identity").toString());
        // Metadata is on the Player interface, not root
        QDBusInterface playerIface(service, QStringLiteral("/org/mpris/MediaPlayer2"),
                                   QStringLiteral("org.mpris.MediaPlayer2.Player"),
                                   QDBusConnection::sessionBus());
        if (!playerIface.isValid()) return out;
        const QVariant metadata = playerIface.property("Metadata");
        const QVariantMap meta = metadata.toMap();
        out.insert(QStringLiteral("title"),
                   meta.value(QStringLiteral("xesam:title")).toString());
        out.insert(QStringLiteral("artist"),
                   (meta.value(QStringLiteral("xesam:artist")).toStringList()).join(", "));
        out.insert(QStringLiteral("status"),
                   player.property("PlaybackStatus").toString());
        return out;
    }

    Q_INVOKABLE void control(const QString& service, const QString& action) {
        QDBusInterface player(service, QStringLiteral("/org/mpris/MediaPlayer2"),
                              QStringLiteral("org.mpris.MediaPlayer2.Player"),
                              QDBusConnection::sessionBus());
        if (!player.isValid()) return;
        player.asyncCall(action);
    }

signals:
    void playersChanged();

private:
    QStringList m_players;
};

} // namespace BytwX
