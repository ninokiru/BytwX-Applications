#pragma once

// BytwX Files core (M5.2): directory model with real operations —
// copy/move/rename/trash/delete. Privileged mounts are NOT handled here
// (org.bytwx.Storage.v1 covers them). Trash uses QFile::moveToTrash.

#include <QAbstractListModel>
#include <QDir>
#include <QFileInfo>

namespace BytwX {

class FileModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(QString path READ path NOTIFY pathChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Roles { NameRole = Qt::UserRole + 1, IsDirRole, SizeRole, ModifiedRole };

    explicit FileModel(QObject* parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    [[nodiscard]] QString path() const { return m_path; }
    [[nodiscard]] int count() const { return static_cast<int>(m_entries.size()); }

    Q_INVOKABLE void navigate(const QString& path);
    Q_INVOKABLE void navigateHome();
    Q_INVOKABLE void navigateUp();
    Q_INVOKABLE bool copy(const QString& sourcePath, const QString& destDir);
    Q_INVOKABLE bool move(const QString& sourcePath, const QString& destDir);
    Q_INVOKABLE bool rename(const QString& sourcePath, const QString& newName);
    Q_INVOKABLE bool trash(const QString& path);
    Q_INVOKABLE bool remove(const QString& path);
    Q_INVOKABLE void mkdir(const QString& name);
    Q_INVOKABLE QString uniqueName(const QString& base) const;
    Q_INVOKABLE void openFile(const QString& path);

signals:
    void pathChanged();
    void countChanged();
    void errorOccurred(const QString& message);

private:
    void reload();

    QString m_path;
    QFileInfoList m_entries;
};

} // namespace BytwX
