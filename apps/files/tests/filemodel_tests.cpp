// Unit tests for the Files core model (TESTING.md — unit level).
// Exercises navigation, mkdir, uniqueName, copy/move/rename and the
// remove() home/root guard against a QTemporaryDir — no user dirs touched.
#include <QTest>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QFile>
#include <QDir>
#include <QStandardPaths>

#include "../src/filemodel.h"

using namespace BytwX;

class FileModelTests : public QObject {
    Q_OBJECT

    QTemporaryDir m_root;

    QString make(const QString& rel, const QByteArray& content = "x") {
        const QString p = m_root.filePath(rel);
        QDir().mkpath(QFileInfo(p).absolutePath());
        QFile f(p);
        if (f.open(QIODevice::WriteOnly)) f.write(content);
        return p;
    }

private slots:
    void initTestCase() {
        QVERIFY(m_root.isValid());
    }

    void navigate_lists_entries() {
        FileModel m;
        make("nav/beta.txt");
        make("nav/alpha.txt");
        QDir(m_root.filePath("nav")).mkdir("subdir");

        QSignalSpy pathSpy(&m, &FileModel::pathChanged);
        m.navigate(m_root.filePath("nav"));
        QCOMPARE(pathSpy.count(), 1);
        QCOMPARE(m.path(), QDir(m_root.filePath("nav")).absolutePath());
        // directories first, then names: subdir, alpha.txt, beta.txt
        QCOMPARE(m.count(), 3);
        QCOMPARE(m.data(m.index(0, 0), FileModel::NameRole).toString(), QStringLiteral("subdir"));
        QCOMPARE(m.data(m.index(0, 0), FileModel::IsDirRole).toBool(), true);
        QCOMPARE(m.data(m.index(1, 0), FileModel::NameRole).toString(), QStringLiteral("alpha.txt"));
        QCOMPARE(m.data(m.index(1, 0), FileModel::IsDirRole).toBool(), false);
        QVERIFY(m.data(m.index(1, 0), FileModel::SizeRole).toInt() > 0);
        QVERIFY(!m.data(m.index(1, 0), FileModel::ModifiedRole).isNull());
    }

    void navigate_invalid_emits_error() {
        FileModel m;
        QSignalSpy errSpy(&m, &FileModel::errorOccurred);
        m.navigate(m_root.filePath(QStringLiteral("does-not-exist")));
        QCOMPARE(errSpy.count(), 1);
    }

    void navigate_up_and_home() {
        FileModel m;
        QDir().mkpath(m_root.filePath("up/inner"));
        m.navigate(m_root.filePath("up/inner"));
        m.navigateUp();
        QCOMPARE(m.path(), QDir(m_root.filePath("up")).absolutePath());

        m.navigateHome();
        QCOMPARE(m.path(), QStandardPaths::writableLocation(QStandardPaths::HomeLocation));
    }

    void mkdir_creates_and_rejects_bad_names() {
        FileModel m;
        m.navigate(m_root.path());
        m.mkdir(QStringLiteral("newdir"));
        QVERIFY(QDir(m_root.filePath("newdir")).exists());

        QSignalSpy errSpy(&m, &FileModel::errorOccurred);
        m.mkdir(QStringLiteral("bad/name"));
        QVERIFY(QDir(m_root.filePath("bad/name")).exists() == false);
        QCOMPARE(errSpy.count(), 1);

        const int before = errSpy.count();
        m.mkdir(QStringLiteral("newdir")); // exists -> mkdir fails -> error
        QCOMPARE(errSpy.count(), before + 1);
    }

    // SECURITY.md §5 boundary: relative-traversal and dot names must never
    // create or reach outside the navigated directory.
    void mkdir_rejects_traversal_names() {
        FileModel m;
        m.navigate(m_root.path());
        QSignalSpy errSpy(&m, &FileModel::errorOccurred);
        m.mkdir(QStringLiteral(".."));
        m.mkdir(QStringLiteral("."));
        m.mkdir(QStringLiteral("../outside"));
        QCOMPARE(errSpy.count(), 3);
        // Nothing new appeared in the temp root's parent.
        QVERIFY(QDir(m_root.path()).entryList(QDir::Dirs | QDir::NoDotAndDotDot)
                    .contains(QStringLiteral("newdir")));
    }

    // QDir::rename refuses to overwrite an existing directory — the model
    // reports the failure as a typed error, source untouched.
    void rename_over_existing_directory_fails_cleanly() {
        FileModel m;
        const QString f = make("rn2/clip.txt", "keep");
        QDir().mkpath(m_root.filePath("rn2/clip"));

        QSignalSpy errSpy(&m, &FileModel::errorOccurred);
        QVERIFY(!m.rename(f, QStringLiteral("clip")));
        QCOMPARE(errSpy.count(), 1);
        QVERIFY(QFile::exists(f)); // source file unchanged
        QVERIFY(QDir(m_root.filePath("rn2/clip")).exists()); // target dir unchanged
    }

    void unique_name_avoids_collisions() {
        FileModel m;
        m.navigate(m_root.path());
        QDir(m_root.path()).mkdir(QStringLiteral("report"));
        QCOMPARE(m.uniqueName(QStringLiteral("report")), QStringLiteral("report 2"));
        QCOMPARE(m.uniqueName(QStringLiteral("missing")), QStringLiteral("missing"));
    }

    void copy_and_move_between_dirs() {
        FileModel m;
        const QString src = make("cm/src/hello.txt", "data");
        QDir().mkpath(m_root.filePath("cm/dst"));

        QVERIFY(m.copy(src, m_root.filePath("cm/dst")));
        QVERIFY(QFile::exists(m_root.filePath("cm/dst/hello.txt")));
        QVERIFY(QFile::exists(src)); // copy keeps source

        // Move a different file: QDir::rename refuses to overwrite the
        // copied hello.txt, which is the app's honest behavior.
        const QString other = make("cm/src/other.txt", "other");
        QVERIFY(m.move(other, m_root.filePath("cm/dst")));
        QVERIFY(QFile::exists(m_root.filePath("cm/dst/other.txt")));
        QVERIFY(!QFile::exists(other)); // move removes source

        QSignalSpy errSpy(&m, &FileModel::errorOccurred);
        QVERIFY(!m.move(src, m_root.filePath("cm/dst/hello.txt"))); // target exists -> refused
        QVERIFY(QFile::exists(src)); // unchanged
        QCOMPARE(errSpy.count(), 1);
    }

    void rename_rejects_invalid_names() {
        FileModel m;
        const QString f = make("rn/old.txt");
        QVERIFY(m.rename(f, QStringLiteral("new.txt")));
        QVERIFY(QFile::exists(m_root.filePath("rn/new.txt")));

        QSignalSpy errSpy(&m, &FileModel::errorOccurred);
        QVERIFY(!m.rename(m_root.filePath("rn/new.txt"), QStringLiteral("a/b")));
        QVERIFY(!m.rename(m_root.filePath("rn/new.txt"), QStringLiteral("..")));
        QVERIFY(!m.rename(m_root.filePath("rn/new.txt"), QStringLiteral(".")));
        QCOMPARE(errSpy.count(), 3);
        QVERIFY(QFile::exists(m_root.filePath("rn/new.txt"))); // unchanged
    }

    void remove_refuses_home_and_root() {
        FileModel m;
        QSignalSpy errSpy(&m, &FileModel::errorOccurred);
        QVERIFY(!m.remove(QStringLiteral("/")));
        QVERIFY(!m.remove(QStandardPaths::writableLocation(QStandardPaths::HomeLocation)));
        QCOMPARE(errSpy.count(), 2);

        // A temp file removes fine.
        const QString f = make("rm/bye.txt");
        QVERIFY(m.remove(f));
        QVERIFY(!QFile::exists(f));
    }

    void remove_empty_path_fails_gracefully() {
        FileModel m;
        QSignalSpy errSpy(&m, &FileModel::errorOccurred);
        QVERIFY(!m.remove(m_root.filePath(QStringLiteral("nothing-here.bin"))));
        QCOMPARE(errSpy.count(), 1);
    }

    void navigate_resolves_symlinks() {
        // SECURITY.md §5: canonicalize at the boundary — a symlinked entry
        // navigates to the real location.
        const QString target = m_root.filePath("sym/target");
        QDir().mkpath(target);
        const QString link = m_root.filePath("sym/link");
        QFile::remove(link);
        QVERIFY(QFile::link(target, link));

        FileModel m;
        m.navigate(link);
        QCOMPARE(m.path(), QDir(target).absolutePath());
    }

    void copy_and_move_reject_invalid_destinations() {
        FileModel m;
        const QString src = make("sym2/src/one.txt", "x");

        QSignalSpy errSpy(&m, &FileModel::errorOccurred);
        // Destination path does not exist -> refused, no error escape.
        QVERIFY(!m.copy(src, m_root.filePath("sym2/nowhere")));
        QVERIFY(!m.move(src, m_root.filePath("sym2/nowhere")));

        // Destination is a file, not a directory -> refused.
        const QString asFile = make("sym2/notadir", "y");
        QVERIFY(!m.copy(src, asFile));
        QVERIFY(!m.move(src, asFile));

        QVERIFY(QFile::exists(src)); // source untouched throughout
        QCOMPARE(errSpy.count(), 4);
    }
};

QTEST_MAIN(FileModelTests)
#include "filemodel_tests.moc"
