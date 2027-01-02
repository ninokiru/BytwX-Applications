#include "filemodel.h"

#include <QFile>
#include <QStandardPaths>
#include <QDesktopServices>
#include <QUrl>

namespace BytwX {

FileModel::FileModel(QObject* parent)
    : QAbstractListModel(parent) {
    navigateHome();
}

int FileModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(m_entries.size());
}

QVariant FileModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() >= m_entries.size()) {
        return {};
    }
    const QFileInfo& info = m_entries.at(index.row());
    switch (role) {
    case NameRole: return info.fileName();
    case IsDirRole: return info.isDir();
    case SizeRole: return info.isDir() ? -1 : info.size();
    case ModifiedRole: return info.lastModified();
    default: return {};
    }
}

QHash<int, QByteArray> FileModel::roleNames() const {
    return {
        {NameRole, "name"},
        {IsDirRole, "isDir"},
        {SizeRole, "size"},
        {ModifiedRole, "modified"},
    };
}

void FileModel::reload() {
    beginResetModel();
    m_entries.clear();
    if (!m_path.isEmpty()) {
        const QDir dir(m_path);
        // Directories first, then case-insensitive name order (M1.4 §1 sort).
        m_entries = dir.entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden,
                                      QDir::DirsFirst | QDir::Name);
    }
    endResetModel();
    emit countChanged();
}

void FileModel::navigate(const QString& path) {
    const QDir dir(path);
    if (!dir.exists() || !dir.isReadable()) {
        emit errorOccurred(QStringLiteral("Thư mục không tồn tại hoặc không đọc được"));
        return;
    }
    // Canonicalize at the boundary (SECURITY.md §5): resolve symlinks so the
    // model and its guards reason about the real location, not an alias.
    const QString canonical = dir.canonicalPath();
    if (canonical.isEmpty()) {
        emit errorOccurred(QStringLiteral("Không phân giải được đường dẫn"));
        return;
    }
    m_path = canonical;
    emit pathChanged();
    reload();
}

void FileModel::navigateHome() {
    const QString home = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    navigate(home);
}

void FileModel::navigateUp() {
    QDir dir(m_path);
    if (dir.cdUp()) {
        navigate(dir.absolutePath());
    }
}

bool FileModel::copy(const QString& sourcePath, const QString& destDir) {
    const QFileInfo src(sourcePath);
    if (!src.exists()) {
        emit errorOccurred(QStringLiteral("Tệp nguồn không tồn tại"));
        return false;
    }
    // Canonicalize the destination directory (SECURITY.md §5) and refuse
    // anything that is not a real, readable directory.
    const QString dest = QDir(destDir).canonicalPath();
    if (dest.isEmpty() || !QFileInfo(dest).isDir() || !QFileInfo(dest).isReadable()) {
        emit errorOccurred(QStringLiteral("Thư mục đích không hợp lệ"));
        return false;
    }
    const QString target = dest + QLatin1Char('/') + src.fileName();
    if (src.isDir()) {
        emit errorOccurred(QStringLiteral("Sao chép thư mục chưa hỗ trợ — dùng Di chuyển"));
        return false;
    }
    if (QFileInfo(sourcePath).canonicalFilePath() == QFileInfo(target).canonicalFilePath()) {
        return true; // same file, no-op
    }
    if (QFileInfo::exists(target) && !QFile::remove(target)) {
        emit errorOccurred(QStringLiteral("Không thể ghi đè tệp đích"));
        return false;
    }
    const bool ok = QFile::copy(sourcePath, target);
    if (!ok) emit errorOccurred(QStringLiteral("Sao chép thất bại"));
    if (dest == m_path) reload();
    return ok;
}

bool FileModel::move(const QString& sourcePath, const QString& destDir) {
    const QFileInfo src(sourcePath);
    if (!src.exists()) {
        emit errorOccurred(QStringLiteral("Tệp nguồn không tồn tại"));
        return false;
    }
    const QString dest = QDir(destDir).canonicalPath();
    if (dest.isEmpty() || !QFileInfo(dest).isDir() || !QFileInfo(dest).isWritable()) {
        emit errorOccurred(QStringLiteral("Thư mục đích không hợp lệ"));
        return false;
    }
    const QString target = dest + QLatin1Char('/') + src.fileName();
    const bool ok = QDir().rename(sourcePath, target);
    if (!ok) emit errorOccurred(QStringLiteral("Di chuyển thất bại"));
    reload();
    return ok;
}

bool FileModel::rename(const QString& sourcePath, const QString& newName) {
    if (newName.contains(QLatin1Char('/')) || newName == QLatin1String("..") || newName == QLatin1String(".") || newName.contains(QChar(0))) {
        emit errorOccurred(QStringLiteral("Invalid name"));
        return false;
    }
    const QFileInfo src(sourcePath);
    const bool ok = QDir().rename(sourcePath, src.absolutePath() + QLatin1Char('/') + newName);
    if (!ok) emit errorOccurred(QStringLiteral("Đổi tên thất bại"));
    reload();
    return ok;
}

bool FileModel::trash(const QString& path) {
    const bool ok = QFile::moveToTrash(path, nullptr);
    if (!ok) emit errorOccurred(QStringLiteral("Bỏ vào thùng rác thất bại"));
    reload();
    return ok;
}

bool FileModel::remove(const QString& path) {
    const QFileInfo info(path);
    const QString canonical = info.canonicalFilePath();
    const QString home = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    if (canonical == home || canonical == QStringLiteral("/")) {
        emit errorOccurred(QStringLiteral("Refusing to delete home directory or root"));
        return false;
    }
    const bool ok = info.isDir() ? QDir(path).removeRecursively() : QFile::remove(path);
    if (!ok) emit errorOccurred(QStringLiteral("Xóa thất bại"));
    reload();
    return ok;
}

QString FileModel::uniqueName(const QString& base) const {
    QString candidate = base;
    int n = 2;
    while (QDir(m_path).exists(candidate)) {
        candidate = base + QStringLiteral(" %1").arg(n++);
    }
    return candidate;
}

void FileModel::openFile(const QString& path) {
    if (!QFileInfo::exists(path)) return;
    QDesktopServices::openUrl(QUrl::fromLocalFile(path));
}

void FileModel::mkdir(const QString& name) {
    if (name.isEmpty() || name.contains(QLatin1Char('/'))) {
        emit errorOccurred(QStringLiteral("Tên thư mục không hợp lệ"));
        return;
    }
    if (!QDir(m_path).mkdir(name)) {
        emit errorOccurred(QStringLiteral("Tạo thư mục thất bại"));
    }
    reload();
}

} // namespace BytwX
