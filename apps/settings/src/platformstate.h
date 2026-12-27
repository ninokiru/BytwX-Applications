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

    Q_INVOKABLE QVariant setting(const QString& key, const QVariant& fallback) const;
    Q_INVOKABLE void setSetting(const QString& key, const QVariant& value);
    Q_INVOKABLE void setBrightness(int percent);
    Q_INVOKABLE void suspend() { powerAction("Suspend"); }
    Q_INVOKABLE void reboot() { powerAction("Reboot"); }
    Q_INVOKABLE void shutdown() { powerAction("Shutdown"); }

    Q_INVOKABLE void refresh();

signals:
    void connectedChanged();
    void powerChanged();
    void brightnessChanged();

private:
    QVariant daemonCall(const QString& service, const QString& method,
                        const QVariantList& args = {}) const;
    void powerAction(const QString& name);

    bool m_connected = false;
    int m_battery = 100;
    QString m_status = QStringLiteral("NotPresent");
    int m_brightness = 80;
    bool m_hasBacklight = false;
};

} // namespace BytwX
