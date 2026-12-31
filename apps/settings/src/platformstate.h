#pragma once

// BytwX Settings app platform state (M5.1): typed reads/writes across the
// org.bytwx.* daemons (theme via org.bytwx.Settings; brightness, battery,
// power via their daemons). Honest states when daemons are absent.
#include <QObject>
#include <QTimer>
#include <QVariant>

namespace BytwX {

class PlatformState : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool daemonsConnected READ daemonsConnected NOTIFY connectedChanged)
    Q_PROPERTY(int batteryPercent READ batteryPercent NOTIFY powerChanged)
    Q_PROPERTY(QString batteryStatus READ batteryStatus NOTIFY powerChanged)
    Q_PROPERTY(int brightness READ brightness NOTIFY brightnessChanged)
    Q_PROPERTY(bool hasBacklight READ hasBacklight NOTIFY brightnessChanged)
    // Network (org.bytwx.Network.v1) + Bluetooth (org.bytwx.Bluetooth.v1)
    Q_PROPERTY(bool wirelessEnabled READ wirelessEnabled NOTIFY networkChanged)
    Q_PROPERTY(bool bluetoothAvailable READ bluetoothAvailable NOTIFY bluetoothChanged)
    Q_PROPERTY(bool bluetoothPowered READ bluetoothPowered NOTIFY bluetoothChanged)

public:
    explicit PlatformState(QObject* parent = nullptr) : QObject(parent) {
        auto* t = new QTimer(this);
        connect(t, &QTimer::timeout, this, &PlatformState::refresh);
        t->start(5000);
        refresh();
    }

    [[nodiscard]] bool daemonsConnected() const { return m_connected; }
    [[nodiscard]] int batteryPercent() const { return m_battery; }
    [[nodiscard]] QString batteryStatus() const { return m_status; }
    [[nodiscard]] int brightness() const { return m_brightness; }
    [[nodiscard]] bool hasBacklight() const { return m_hasBacklight; }
    [[nodiscard]] bool wirelessEnabled() const { return m_wirelessEnabled; }
    [[nodiscard]] bool bluetoothAvailable() const { return m_bluetoothAvailable; }
    [[nodiscard]] bool bluetoothPowered() const { return m_bluetoothPowered; }

    Q_INVOKABLE QVariant setting(const QString& key, const QVariant& fallback) const;
    Q_INVOKABLE void setSetting(const QString& key, const QVariant& value);
    // Privacy Center (P1): "Clear all saved data" must match its label —
    // removes BytwX state (notification history) and cache directories and
    // returns what was cleared. Settings keys are reset separately via
    // SetSetting (the daemon's storage is not deleted while it runs —
    // values would resurrect on the next Set).
    Q_INVOKABLE QString clearSavedData();
    Q_INVOKABLE void setBrightness(int percent);
    Q_INVOKABLE void setWirelessEnabled(bool enabled);
    Q_INVOKABLE void setBluetoothPowered(bool powered);
    Q_INVOKABLE void suspend() { powerAction("Suspend"); }
    Q_INVOKABLE void reboot() { powerAction("Reboot"); }
    Q_INVOKABLE void shutdown() { powerAction("Shutdown"); }

    Q_INVOKABLE void refresh();

signals:
    void connectedChanged();
    void networkChanged();
    void bluetoothChanged();
    void powerChanged();
    void brightnessChanged();

private:
    QVariant daemonProperty(const QString& service, const QString& name) const;
    QVariant daemonCall(const QString& service, const QString& method,
                        const QVariantList& args = {}) const;
    void powerAction(const QString& name);

    bool m_connected = false;
    int m_battery = 100;
    QString m_status = QStringLiteral("NotPresent");
    int m_brightness = 80;
    bool m_hasBacklight = false;
    bool m_wirelessEnabled = false;
    bool m_bluetoothAvailable = false;
    bool m_bluetoothPowered = false;
};

} // namespace BytwX
