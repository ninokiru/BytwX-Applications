#include "platformstate.h"

#include <QDBusInterface>
#include <QDBusMessage>

namespace BytwX {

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

    const QVariant battery = daemonCall(QStringLiteral("org.bytwx.Power"), QStringLiteral("BatteryPercent"));
    if (battery.isValid()) {
        anyConnected = true;
        m_battery = battery.toInt();
        const QVariant status = daemonCall(QStringLiteral("org.bytwx.Power"), QStringLiteral("BatteryStatus"));
        m_status = status.isValid() ? status.toString() : QStringLiteral("Unknown");
        emit powerChanged();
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

void PlatformState::powerAction(const QString& name) {
    daemonCall(QStringLiteral("org.bytwx.Power"), name);
}

} // namespace BytwX
