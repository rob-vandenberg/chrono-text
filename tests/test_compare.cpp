// SPDX-License-Identifier: AGPL-3.0-only
//
// Chrono Text, a text editor for Linux.
// Copyright (C) 2026 Rob Vandenberg <RobVandenberg64@gmail.com>
//
// This program is free software: you can redistribute it and/or modify it
// under the terms of the GNU Affero General Public License version 3 as
// published by the Free Software Foundation.
//
// This program is distributed in the hope that it will be useful, but
// WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero
// General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License
// along with this program. If not, see <https://www.gnu.org/licenses/>.

#include "compare/compared_lines.h"

#include <QFile>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_compare.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

using namespace chrono_text;

// Comparing two texts: which lines go with which, and what they are.
class TestCompare : public QObject
{
    Q_OBJECT

private slots:
    void marks_data();
    void marks();
    void levelLines();
    void litParts_data();
    void litParts();
    void ticks_data();
    void ticks();
    void smallTexts_data();
    void smallTexts();
    void lineEndsDontCount();
    void aCancelledOne();

private:
    static QByteArray read(const QString &name);
    static ComparedLines compare(const QByteArray &old, const QByteArray &now, const CompareTicks &ticks = {});
    // The numbers of the lines with this mark, from 1.
    static QString numbers(const std::vector<ComparedLine> &lines, LineKind kind);
    static QString lit(const QByteArray &text, const std::vector<ComparedLine> &lines, int line);
};

QByteArray TestCompare::read(const QString &name)
{
    QFile file(QStringLiteral(CHRONO_TEXT_TEST_DATA) + "/compare/" + name + ".txt");
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

ComparedLines TestCompare::compare(const QByteArray &old, const QByteArray &now, const CompareTicks &ticks)
{
    CompareProgress progress;
    return compareTexts({old, now}, ticks, progress).value();
}

QString TestCompare::numbers(const std::vector<ComparedLine> &lines, LineKind kind)
{
    QStringList found;
    for (std::size_t line = 0; line < lines.size(); ++line) {
        if (lines[line].kind == kind)
            found << QString::number(line + 1);
    }
    return found.join(' ');
}

QString TestCompare::lit(const QByteArray &text, const std::vector<ComparedLine> &lines, int line)
{
    const QByteArray words = text.split('\n').at(line - 1);
    QStringList found;
    for (const LitPart &part : lines.at(static_cast<std::size_t>(line - 1)).lit)
        found << QString::fromUtf8(words.mid(part.start, part.length));
    return found.join('|');
}

void TestCompare::marks_data()
{
    QTest::addColumn<QString>("first");
    QTest::addColumn<QString>("second");
    QTest::addColumn<int>("side");
    QTest::addColumn<QString>("alone");
    QTest::addColumn<QString>("changed");
    QTest::addColumn<QString>("moved");
    QTest::newRow("the old text") << "a" << "b" << 0 << "3 13 18" << "4 5 11 12 15" << "6 7 8";
    QTest::newRow("the new text") << "a" << "b" << 1 << "6 7 14 16" << "3 4 9 10 12" << "18 19 20";
}

void TestCompare::marks()
{
    QFETCH(QString, first);
    QFETCH(QString, second);
    QFETCH(int, side);
    const std::vector<ComparedLine> lines = compare(read(first), read(second)).at(static_cast<std::size_t>(side));
    QTEST(numbers(lines, LineKind::Alone), "alone");
    QTEST(numbers(lines, LineKind::Changed), "changed");
    QTEST(numbers(lines, LineKind::Moved), "moved");
}

void TestCompare::levelLines()
{
    const ComparedLines lines = compare(read("a"), read("b"));
    for (const auto &[old, now] : {std::pair(4, 3), {5, 4}, {9, 5}, {10, 8}, {11, 9}, {12, 10}, {14, 11}, {15, 12}, {20, 21}}) {
        QCOMPARE(lines[0].at(static_cast<std::size_t>(old - 1)).partner, now - 1);
        QCOMPARE(lines[1].at(static_cast<std::size_t>(now - 1)).partner, old - 1);
        QVERIFY(lines[0].at(static_cast<std::size_t>(old - 1)).isLevel());
    }
    // A moved line knows its other place, and doesn't stand level with it.
    QCOMPARE(lines[0].at(5).partner, 17);
    QVERIFY(!lines[0].at(5).isLevel());
}

void TestCompare::litParts_data()
{
    QTest::addColumn<QString>("old");
    QTest::addColumn<QString>("now");
    QTest::addColumn<QString>("litInOld");
    QTest::addColumn<QString>("litInNew");
    QTest::newRow("a number") << "int count = 1;" << "int count = 25;" << "1" << "25";
    QTest::newRow("two words") << "the quick brown fox jumps" << "the quick red fox jumped" << "brown|jumps" << "red|jumped";
    QTest::newRow("a sign") << "red green blue yellow" << "red green blue yellow!" << "" << "!";
    QTest::newRow("in an address") << "http://a.b/c?d=1" << "http://a.b/e?d=1" << "c" << "e";
    QTest::newRow("letters beyond ASCII") << QString::fromUtf8("één twee drie vier") << QString::fromUtf8("één tweeën drie vier") << "twee" << QString::fromUtf8("tweeën");
}

void TestCompare::litParts()
{
    QFETCH(QString, old);
    QFETCH(QString, now);
    const ComparedLines lines = compare("same\n" + old.toUtf8() + "\nsame", "same\n" + now.toUtf8() + "\nsame");
    QCOMPARE(numbers(lines[0], LineKind::Changed), "2");
    QTEST(lit("same\n" + old.toUtf8(), lines[0], 2), "litInOld");
    QTEST(lit("same\n" + now.toUtf8(), lines[1], 2), "litInNew");
}

void TestCompare::ticks_data()
{
    QTest::addColumn<CompareTicks>("ticks");
    QTest::addColumn<int>("line");  // of a.txt
    QTest::addColumn<LineKind>("without");
    QTest::addColumn<LineKind>("with");
    QTest::newRow("spaces") << CompareTicks{.ignoresSpaces = true} << 11 << LineKind::Changed << LineKind::Equal;
    QTest::newRow("case") << CompareTicks{.ignoresCase = true} << 12 << LineKind::Changed << LineKind::Equal;
    QTest::newRow("empty lines") << CompareTicks{.ignoresEmptyLines = true} << 13 << LineKind::Alone << LineKind::Ignored;
    QTest::newRow("moves") << CompareTicks{.detectsMoves = false} << 6 << LineKind::Moved << LineKind::Alone;
}

void TestCompare::ticks()
{
    QFETCH(CompareTicks, ticks);
    QFETCH(int, line);
    const auto at = static_cast<std::size_t>(line - 1);
    QTEST(compare(read("a"), read("b"))[0].at(at).kind, "without");
    QTEST(compare(read("a"), read("b"), ticks)[0].at(at).kind, "with");
}

void TestCompare::smallTexts_data()
{
    QTest::addColumn<QByteArray>("old");
    QTest::addColumn<QByteArray>("now");
    QTest::addColumn<bool>("same");
    QTest::newRow("both empty") << QByteArray() << QByteArray() << true;
    QTest::newRow("one empty") << QByteArray() << QByteArray("a\nb") << false;
    QTest::newRow("the same") << QByteArray("a\nb\n") << QByteArray("a\nb\n") << true;
    QTest::newRow("a last line end") << QByteArray("a\nb") << QByteArray("a\nb\n") << false;
}

void TestCompare::smallTexts()
{
    QFETCH(QByteArray, old);
    QFETCH(QByteArray, now);
    const ComparedLines lines = compare(old, now);
    QTEST(isSame(lines), "same");
    QCOMPARE(lines[0].size(), static_cast<std::size_t>(old.count('\n') + 1));
    QCOMPARE(lines[1].size(), static_cast<std::size_t>(now.count('\n') + 1));
}

void TestCompare::lineEndsDontCount()
{
    QVERIFY(isSame(compare("a\nb\nc", "a\r\nb\rc")));
}

void TestCompare::aCancelledOne()
{
    CompareProgress progress;
    progress.isCancelled = true;
    const QByteArray one = QByteArray("some words\n").repeated(20000);
    const QByteArray other = QByteArray("other words here\n").repeated(20000);
    QVERIFY(!compareTexts({one, other}, {}, progress));
}

QTEST_GUILESS_MAIN(TestCompare)
#include "test_compare.moc"
