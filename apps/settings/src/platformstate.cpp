#include "platformstate.h"

#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusVariant>
#include <QDir>

namespace BytwX {

namespace {
// XDG base-dir helpers (spec fallbacks match the documented data locations).
QString xdgStateHome() {
    const QString base = qEnvironmentVariable("XDG_STATE_HOME");
    return base.isEmpty() ? QDir::homePath() + QStringLiteral("/.local/state") : base;
}
QString xdgCacheHome() {
    const QString base = qEnvironmentVariable("XDG_CACHE_HOME");
    return base.isEmpty() ? QDir::homePath() + QStringLiteral("/.cache") : base;
}
} // namespace

QString PlatformState::clearSavedData() {
    QStringList cleared;
    const QString stateDir = xdgStateHome() + QStringLiteral("/bytwx");
    if (QDir(stateDir).exists()) {
        if (QDir(stateDir).removeRecursively()) {
            cleared << QStringLiteral("state (notification history)");
        } else {
            cleared << QStringLiteral("state (partial — files may remain)");
        }
    }
    const QString cacheDir = xdgCacheHome() + QStringLiteral("/bytwx");
    if (QDir(cacheDir).exists()) {
        if (QDir(cacheDir).removeRecursively()) {
            cleared << QStringLiteral("cache");
        } else {
            cleared << QStringLiteral("cache (partial — files may remain)");
        }
    }
    return cleared.isEmpty() ? QStringLiteral("nothing to clear")
                             : cleared.join(QStringLiteral(", "));
}

QVariant PlatformState::daemonProperty(const QString& service, const QString& name) const {
    // zbus #[zbus(property)] values are served via org.freedesktop.DBus.Properties,
    // not as interface methods.
    QDBusInterface props(service, QStringLiteral("/org/bytwx/") + service.section('.', 2),
                         QStringLiteral("org.freedesktop.DBus.Properties"),
                         QDBusConnection::sessionBus());
    if (!props.isValid()) return {};
    const QDBusMessage reply = props.call(QDBus::Block, QStringLiteral("Get"),
                                          service + QStringLiteral(".v1"), name);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty()) return {};
    return reply.arguments().first().value<QDBusVariant>().variant();
}

QVariant PlatformState::daemonCall(const QString& service, const QString& method,
                                   const QVariantList& args) const {
    QDBusInterface iface(service, QStringLiteral("/org/bytwx/") + service.section('.', 2),
                         service + QStringLiteral(".v1"), QDBusConnection::sessionBus());
    if (!iface.isValid()) return {};
    const QDBusMessage reply = iface.callWithArgumentList(QDBus::Block, method, args);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty()) return {};
    return reply.arguments().first();
}

void PlatformState::refresh() {
    bool anyConnected = false;

    // battery_percent/battery_status are zbus properties on org.bytwx.Power.v1.
    const QVariant battery = daemonProperty(QStringLiteral("org.bytwx.Power"), QStringLiteral("BatteryPercent"));
    if (battery.isValid()) {
        anyConnected = true;
        m_battery = battery.toInt();
        const QVariant status = daemonProperty(QStringLiteral("org.bytwx.Power"), QStringLiteral("BatteryStatus"));
        m_status = status.isValid() ? status.toString() : QStringLiteral("Unknown");
        emit powerChanged();
    }

    const QVariant wireless = daemonCall(QStringLiteral("org.bytwx.Network"), QStringLiteral("WirelessEnabled"));
    if (wireless.isValid()) {
        anyConnected = true;
        m_wirelessEnabled = wireless.toBool();
        emit networkChanged();
    }

    m_bluetoothAvailable = daemonCall(QStringLiteral("org.bytwx.Bluetooth"),
                                      QStringLiteral("AdapterPowered")).isValid();
    if (m_bluetoothAvailable) {
        const QVariant powered = daemonCall(QStringLiteral("org.bytwx.Bluetooth"),
                                            QStringLiteral("AdapterPowered"));
        if (powered.isValid()) {
            m_bluetoothPowered = powered.toBool();
            emit bluetoothChanged();
        }
    }

    const QVariant devices = daemonCall(QStringLiteral("org.bytwx.Display"), QStringLiteral("Devices"));
    if (devices.isValid()) {
        anyConnected = true;
        m_hasBacklight = !devices.toStringList().isEmpty();
        if (m_hasBacklight) {
            const QVariant level = daemonCall(QStringLiteral("org.bytwx.Display"),
                                              QStringLiteral("GetBrightness"),
                                              {devices.toStringList().first()});
            if (level.isValid()) m_brightness = level.toInt();
        }
        emit brightnessChanged();
    }

    if (anyConnected != m_connected) {
        m_connected = anyConnected;
        emit connectedChanged();
    }
}

QVariant PlatformState::setting(const QString& key, const QVariant& fallback) const {
    const QVariant value = daemonCall(QStringLiteral("org.bytwx.Settings"), QStringLiteral("Get"), {key});
    return value.isValid() ? value : fallback;
}

void PlatformState::setSetting(const QString& key, const QVariant& value) {
    daemonCall(QStringLiteral("org.bytwx.Settings"), QStringLiteral("Set"), {key, value});
}

void PlatformState::setBrightness(int percent) {
    const QVariant devices = daemonCall(QStringLiteral("org.bytwx.Display"), QStringLiteral("Devices"));
    if (!devices.isValid() || devices.toStringList().isEmpty()) return;
    daemonCall(QStringLiteral("org.bytwx.Display"), QStringLiteral("SetBrightness"),
               {devices.toStringList().first(), percent});
    m_brightness = percent;
    emit brightnessChanged();
}

void PlatformState::setWirelessEnabled(bool enabled) {
    if (!daemonCall(QStringLiteral("org.bytwx.Network"),
                    QStringLiteral("SetWirelessEnabled"), {enabled}).isValid()
        && !daemonCall(QStringLiteral("org.bytwx.Network"),
                       QStringLiteral("WirelessEnabled")).isValid()) {
        return; // daemon absent — honest no-op
    }
    refresh();
}

void PlatformState::setBluetoothPowered(bool powered) {
    if (!m_bluetoothAvailable) return;
    daemonCall(QStringLiteral("org.bytwx.Bluetooth"),
               QStringLiteral("SetAdapterPowered"), {powered});
    refresh();
}

void PlatformState::powerAction(const QString& name) {
    daemonCall(QStringLiteral("org.bytwx.Power"), name);
}

} // namespace BytwX
