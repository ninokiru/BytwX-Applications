// Unit tests for the Archive Manager core (TESTING.md — unit level).
// Real tar roundtrip against a temp dir; zip roundtrip only when the
// system tools exist (the app shells out to them by design).
#include <QTest>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QStandardPaths>
#include <QFile>
#include <QDir>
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

    // Run one op and wait for the finished signal (busy is async by design).
    void runAndWait(Archives& a, const std::function<void()>& op) {
        QSignalSpy done(&a, &Archives::finished);
        op();
        QVERIFY(QTRY_VERIFY(done.count() > 0));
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
        runAndWait(a, [&] { a.extract(archive, dest); });

        QVERIFY(QFile::exists(dest + "/work/a.txt"));
        QVERIFY(QFile::exists(dest + "/work/b.txt"));
        QCOMPARE(QFile(dest + "/work/a.txt").readAll(), QByteArray("alpha"));
        QCOMPARE(QFile(dest + "/work/b.txt").readAll(), QByteArray("beta"));
    }

    void tar_roundtrip_preserves_content() {
        Archives a;
        QDir().mkpath(m_root.filePath("tar/work"));
        const QString payload = QStringLiteral("line one\nline two\n");
        writeFile(m_root.filePath("tar/work/data.txt"), payload.toUtf8());

        const QString archive = m_root.filePath("tar/pack.tar");
        runAndWait(a, [&] { a.createTarGz(archive, {m_root.filePath("tar/work")}); });

        const QString dest = m_root.filePath("tar/out");
        runAndWait(a, [&] { a.extract(archive, dest); });

        QCOMPARE(QFile(dest + "/work/data.txt").readAll(), payload.toUtf8());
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
        runAndWait(a, [&] { a.extract(archive, dest); });

        QCOMPARE(QFile(dest + "/doc.txt").readAll(), QByteArray("zipped"));
    }

    void extract_bad_archive_reports_error() {
        Archives a;
        const QString bad = m_root.filePath("broken.tar.gz");
        writeFile(bad, "this is not a tarball");

        QSignalSpy done(&a, &Archives::finished);
        a.extract(bad, m_root.filePath("broken-out"));
        QVERIFY(QTRY_VERIFY(done.count() > 0));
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
        QVERIFY(QTRY_VERIFY(done.count() > 0));
        QVERIFY(!a.busy());
        QVERIFY(busySpy.count() >= 2); // on start, on finish
    }
};

QTEST_MAIN(ArchivesTests)
#include "archives_tests.moc"
