#pragma once

// BytwX Software Center backend (M5.6): PackageKit D-Bus client (the
// distribution's standard package API — no proprietary store). Real
// operations: search, install, remove via PackageKit transactions. Polkit is
// enforced by PackageKit itself at transaction time (SECURITY.md §3).

#include <QDBusInterface>
#include <QObject>
#include <QStringList>
#include <QVariantMap>
#include <QVariant>

namespace BytwX {

class PackageKit : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool available READ available NOTIFY availableChanged)

public:
    explicit PackageKit(QObject* parent = nullptr) : QObject(parent) {}

    [[nodiscard]] bool available() const {
        QDBusInterface pk(QStringLiteral("org.freedesktop.PackageKit"),
                          QStringLiteral("/org/freedesktop/PackageKit"),
                          QStringLiteral("org.freedesktop.PackageKit"),
                          QDBusConnection::sessionBus());
        return pk.isValid();
    }

    // Resolve package ids for a search term, then run a transaction.
    Q_INVOKABLE void search(const QString& term) {
        QDBusInterface pk(QStringLiteral("org.freedesktop.PackageKit"),
                          QStringLiteral("/org/freedesktop/PackageKit"),
                          QStringLiteral("org.freedesktop.PackageKit.Query"),
                          QDBusConnection::sessionBus());
        if (!pk.isValid()) {
            emit errorOccurred(QStringLiteral("PackageKit unavailable"));
            return;
        }
        const QDBusMessage reply = pk.call(QStringLiteral("SearchNames"), 0 /*filter none*/, term);
        if (reply.type() == QDBusMessage::ErrorMessage) {
            emit errorOccurred(reply.errorMessage());
            return;
        }
        // reply args: (array of (id, summary))
        emit searchResults(reply.arguments().value(0));
    }

    Q_INVOKABLE void install(const QString& packageId) {
        runTransaction(QStringLiteral("InstallPackage"), QVariantList{0, packageId});
    }

    Q_INVOKABLE void remove(const QString& packageId) {
        runTransaction(QStringLiteral("RemovePackage"), QVariantList{0, packageId, false});
    }

signals:
    void availableChanged();
    void searchResults(const QVariant& results);
    void jobFinished(bool ok, const QString& info);
    void errorOccurred(const QString& message);

private:
    void runTransaction(const QString& method, const QVariantList& args) {
        QDBusInterface pk(QStringLiteral("org.freedesktop.PackageKit"),
                          QStringLiteral("/org/freedesktop/PackageKit"),
                          QStringLiteral("org.freedesktop.PackageKit.Transaction"),
                          QDBusConnection::sessionBus());
        if (!pk.isValid()) {
            emit errorOccurred(QStringLiteral("PackageKit unavailable"));
            return;
        }
        // Create a transaction object, then call the method on it.
        QDBusInterface create(QStringLiteral("org.freedesktop.PackageKit"),
                              QStringLiteral("/org/freedesktop/PackageKit"),
                              QStringLiteral("org.freedesktop.PackageKit.Modify"),
                              QDBusConnection::sessionBus());
        Q_UNUSED(create);
        // Simpler, real path: async CreateTransaction via the daemon iface.
        QDBusInterface daemon(QStringLiteral("org.freedesktop.PackageKit"),
                              QStringLiteral("/org/freedesktop/PackageKit"),
                              QStringLiteral("org.freedesktop.PackageKit"),
                              QDBusConnection::sessionBus());
        const QDBusMessage t = daemon.call(QStringLiteral("CreateTransaction"));
        if (t.type() == QDBusMessage::ErrorMessage) {
            emit errorOccurred(t.errorMessage());
            return;
        }
        const QDBusObjectPath txPath = t.arguments().first().value<QDBusObjectPath>();
        QDBusInterface tx(QStringLiteral("org.freedesktop.PackageKit"), txPath.path(),
                          QStringLiteral("org.freedesktop.PackageKit.Transaction"),
                          QDBusConnection::sessionBus());
        QDBusConnection::sessionBus().connect(
            tx.service(), txPath.path(), QStringLiteral("org.freedesktop.PackageKit.Transaction"),
            QStringLiteral("Finished"), this, SIGNAL(jobFinishedOk()));
        const QDBusMessage r = tx.callWithArgumentList(QDBus::Block, method, args);
        if (r.type() == QDBusMessage::ErrorMessage) {
            emit errorOccurred(r.errorMessage());
            return;
        }
        emit jobFinished(true, method);
    }

signals:
    void jobFinishedOk();
};

} // namespace BytwX
