// Unit tests for /proc parsing (M5.4).
#include <QTest>

#include "../src/procparser.h"

using namespace BytwX;

class ProcTests : public QObject {
    Q_OBJECT

private slots:
    void parses_stat_line_with_spaces_in_name() {
        int pid = 0, ppid = 0;
        QString comm, state;
        // Real kernel example — comm contains spaces and parens.
        QVERIFY(parseProcStat(
            "1234 (Web Brows) S 1000 1234 1234 0 -1 4194560 1 0 0 0 10 5 0 0 20 0 1 0 12345 100 1 18446744073709551615 1 1 0 0 0 0 0 0 0 0 0 0 17 0 0 0 0 0 0",
            &pid, &comm, &state, &ppid));
        QCOMPARE(pid, 1234);
        QCOMPARE(comm, QString("Web Brows"));
        QCOMPARE(state, QString("S"));
        QCOMPARE(ppid, 1000);
    }

    void rejects_malformed_lines() {
        int pid; QString comm, state; int ppid;
        QVERIFY(!parseProcStat("garbage", &pid, &comm, &state, &ppid));
        QVERIFY(!parseProcStat("", &pid, &comm, &state, &ppid));
    }

    void statm_rss_conversion() {
        // field 1 = resident pages: 50 pages * 4 KiB = 200 KiB.
        QCOMPARE(parseStatmRssKb("100 50 40 1 0 200 0", 4), 200L);
        QCOMPARE(parseStatmRssKb("junk", 4), 0L);
    }

    void cpu_total_sums_all_fields() {
        QCOMPARE(parseCpuTotalJiffies("cpu  10 20 30 40"), qulonglong(100));
    }
};

QTEST_MAIN(ProcTests)
#include "proc_tests.moc"
