// Unit tests for the Archive Manager core (TESTING.md — unit level).
// Real tar roundtrip against a temp dir; zip roundtrip only when the
// system tools exist (the app shells out to them by design).
#include <QTest>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QStandardPaths>
#include <QFile>
#include <QDir>
#include <QDirIterator>
#include <QProcess>
#include <functional>

#include "../src/archives.h"

using namespace BytwX;

class ArchivesTests : public QObject {
    Q_OBJECT

    QTemporaryDir m_root;

    static void writeFile(const QString& path, const QByteArray& content) {
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(content);
    }

    static QByteArray readFile(const QString& path) {
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly)) return QByteArray();
        return f.readAll();
    }

    // Run one op and wait for the finished signal (busy is async by design).
    void runAndWait(Archives& a, const std::function<void()>& op) {
        QSignalSpy done(&a, &Archives::finished);
        op();
        QTRY_COMPARE(done.count(), 1);
    }

    // Extract with the destination pre-created (tar -C requires it) and
    // assert the tool actually exited 0 before touching extracted files.
    // QTRY_* macros expand to bare `return;` — unusable in a bool helper,
    // so the wait is done with QSignalSpy::wait directly.
    bool extractTo(Archives& a, const QString& archive, const QString& dest) {
        QDir().mkpath(dest);
        QSignalSpy done(&a, &Archives::finished);
        a.extract(archive, dest);
        if (!done.wait(30000)) {
            qWarning() << "extract timed out";
            return false;
        }
        if (!done.first().first().toBool()) {
            qWarning() << "extract failed:" << done.first().last().toString();
            return false;
        }
        return true;
    }

    // tar/zip store absolute input paths as nested (slash-stripped) members,
    // so extracted files are located by name anywhere under the dest tree.
    static QString findByName(const QString& dir, const QString& fileName) {
        QDirIterator it(dir, QStringList{fileName}, QDir::Files,
                        QDirIterator::Subdirectories);
        return it.next();
    }

private slots:
    void initTestCase() {
        QVERIFY(m_root.isValid());
    }

    void tar_gz_roundtrip() {
        Archives a;
        QDir().mkpath(m_root.filePath("targz/work"));
        writeFile(m_root.filePath("targz/work/a.txt"), "alpha");
        writeFile(m_root.filePath("targz/work/b.txt"), "beta");

        const QString archive = m_root.filePath("targz/pack.tar.gz");
        runAndWait(a, [&] { a.createTarGz(archive, {m_root.filePath("targz/work")}); });

        QVERIFY(QFile::exists(archive));

        const QString dest = m_root.filePath("targz/out");
        QVERIFY(extractTo(a, archive, dest));

        const QString aPath = findByName(dest, QStringLiteral("a.txt"));
        const QString bPath = findByName(dest, QStringLiteral("b.txt"));
        QVERIFY(!aPath.isEmpty());
        QVERIFY(!bPath.isEmpty());
        QCOMPARE(readFile(aPath), QByteArray("alpha"));
        QCOMPARE(readFile(bPath), QByteArray("beta"));
    }

    void tar_roundtrip_preserves_content() {
        Archives a;
        QDir().mkpath(m_root.filePath("tar/work"));
        const QString payload = QStringLiteral("line one\nline two\n");
        writeFile(m_root.filePath("tar/work/data.txt"), payload.toUtf8());

        const QString archive = m_root.filePath("tar/pack.tar");
        runAndWait(a, [&] { a.createTarGz(archive, {m_root.filePath("tar/work")}); });

        const QString dest = m_root.filePath("tar/out");
        QVERIFY(extractTo(a, archive, dest));

        const QString dataPath = findByName(dest, QStringLiteral("data.txt"));
        QVERIFY(!dataPath.isEmpty());
        QCOMPARE(readFile(dataPath), payload.toUtf8());
    }

    void zip_roundtrip_when_tools_available() {
        if (QStandardPaths::findExecutable(QStringLiteral("zip")).isEmpty()
            || QStandardPaths::findExecutable(QStringLiteral("unzip")).isEmpty()) {
            QSKIP("zip/unzip not installed on this runner");
        }
        Archives a;
        QDir().mkpath(m_root.filePath("zip/work"));
        writeFile(m_root.filePath("zip/work/doc.txt"), "zipped");

        const QString archive = m_root.filePath("zip/pack.zip");
        runAndWait(a, [&] { a.createZip(archive, {m_root.filePath("zip/work/doc.txt")}); });

        QVERIFY(QFile::exists(archive));

        const QString dest = m_root.filePath("zip/out");
        QVERIFY(extractTo(a, archive, dest));

        const QString docPath = findByName(dest, QStringLiteral("doc.txt"));
        QVERIFY(!docPath.isEmpty());
        const QByteArray content = readFile(docPath);
        if (content != QByteArray("zipped")) {
            qWarning() << "unexpected content:" << content << "size:" << content.size();
        }
        QCOMPARE(content, QByteArray("zipped"));
    }

    void extract_bad_archive_reports_error() {
        Archives a;
        const QString bad = m_root.filePath("broken.tar.gz");
        writeFile(bad, "this is not a tarball");

        QSignalSpy done(&a, &Archives::finished);
        a.extract(bad, m_root.filePath("broken-out"));
        QTRY_COMPARE(done.count(), 1);
        // tar exits nonzero on garbage input
        QVERIFY(!done.first().first().toBool());
    }

    void busy_flag_resets_after_each_op() {
        Archives a;
        QVERIFY(!a.busy());
        QDir().mkpath(m_root.filePath("busy/work"));
        writeFile(m_root.filePath("busy/work/x.txt"), "x");

        const QString archive = m_root.filePath("busy/pack.tar.gz");
        QSignalSpy busySpy(&a, &Archives::busyChanged);
        QSignalSpy done(&a, &Archives::finished);
        a.createTarGz(archive, {m_root.filePath("busy/work")});
        QTRY_COMPARE(done.count(), 1);
        QVERIFY(!a.busy());
        QVERIFY(busySpy.count() >= 2); // on start, on finish
    }

    // SECURITY.md §5 boundary: an archive whose members escape the
    // destination (../evil.txt) must never place a file outside the
    // destination tree. GNU tar (1.34+) and unzip both refuse such members;
    // whatever the tool decides, nothing lands outside `dest`.
    void extract_refuses_path_traversal() {
        if (QStandardPaths::findExecutable(QStringLiteral("tar")).isEmpty()) {
            QSKIP("tar not installed on this runner");
        }
        Archives a;
        const QString work = m_root.filePath("trav/work");
        QDir().mkpath(work);
        writeFile(work + "/input.txt", "payload");

        const QString archive = m_root.filePath("trav/evil.tar.gz");
        QProcess t;
        t.setWorkingDirectory(work);
        t.start(QStringLiteral("tar"),
                {QStringLiteral("-czf"), archive, QStringLiteral("--transform"),
                 QStringLiteral("s|^input.txt|../evil.txt|"), QStringLiteral("input.txt")});
        QVERIFY(t.waitForFinished(15000));
        if (t.exitStatus() != QProcess::NormalExit || t.exitCode() != 0) {
            QSKIP("tar refuses to store traversal members on this runner");
        }

        const QString dest = m_root.filePath("trav/out");
        const bool ok = extractTo(a, archive, dest);

        // The payload must NOT exist outside the destination tree, whether
        // the tool refused extraction (ok=false) or sanitized members.
        const QString escaped = m_root.filePath("trav/evil.txt");
        QVERIFY2(!QFile::exists(escaped), "traversal member must not escape dest");
        QVERIFY2(!QFile::exists(m_root.filePath("evil.txt")),
                 "traversal member must not reach the temp root");
        if (ok) {
            // If extraction succeeded, the member stayed inside dest.
            const QString inDest = findByName(dest, QStringLiteral("evil.txt"));
            QVERIFY2(!inDest.isEmpty(), "extracted member must stay under dest");
        }
    }
};

QTEST_MAIN(ArchivesTests)
#include "archives_tests.moc"
