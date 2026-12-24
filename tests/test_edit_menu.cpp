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

#include "application_setup.h"
#include "documents/bookmarks.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "main_window.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QFontDatabase>
#include <QSettings>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_edit_menu.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: The font of the text is there on every system
// v0.2.75: Initial release

using namespace chrono_text;

// Edit › Indent, Convert Case, Line Operations and Blank Operations. In the texts "[" is where the selection starts and "]" where it ends; "|" is the
// caret without a selection.
class TestEditMenu : public QObject
{
    Q_OBJECT

private slots:
    // Columns need a font whose characters are all as wide.
    void initTestCase() { QCOMPARE_GE(QFontDatabase::addApplicationFont(":/fonts/cascadia/CascadiaMono-Regular.ttf"), 0); }
    void init();
    void cleanup();

    void theText_data();
    void theText();
    void nothingToChange();
    void severalCaretsAndBlocks();
    void theCaseOfABlock();
    void theBlockDecidesTheOrder();
    void aLineWithoutANumberStopsTheSort();
    void randomKeepsEveryLine();
    void splitAtTheWidthOfTheWindow();
    void bookmarksStayWithTheirLines();
    void manyLinesAtOnce();
    void theViewStays();
    void theShortcuts();

private:
    ScintillaEditBase *area() const { return m_window->textArea(); }
    Document *document() const { return m_window->documentTabs()->current(); }
    void put(QByteArray text) const;
    QByteArray shown() const;
    void run(Command command) const { m_window->actionFor(command)->trigger(); }
    void selectBlock(int anchorLine, int anchorColumn, int caretLine, int caretColumn) const;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<MainWindow> m_window;
};

void TestEditMenu::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.ini"), QSettings::IniFormat);
    m_window = std::make_unique<MainWindow>(m_settings.get(), QString());
    m_window->resize(900, 600);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
}

void TestEditMenu::cleanup()
{
    document()->setTextFromFile({});
    m_window.reset();
    m_settings.reset();
}

void TestEditMenu::put(QByteArray text) const
{
    // The caret is at the "]" unless the text has "{" and "}": then it is at the start.
    const bool isReversed = text.contains('{');
    const qsizetype caretOnly = text.indexOf('|');
    qsizetype start = text.indexOf(isReversed ? '{' : '[');
    qsizetype end = text.indexOf(isReversed ? '}' : ']') - 1;
    for (const char sign : {'[', ']', '{', '}', '|'})
        text.replace(sign, "");
    if (caretOnly >= 0)
        start = end = caretOnly;
    document()->setTextFromFile(text);
    if (start >= 0)
        area()->send(SCI_SETSELECTION, static_cast<Scintilla::uptr_t>(isReversed ? start : end), isReversed ? end : start);
}

QByteArray TestEditMenu::shown() const
{
    QByteArray text = document()->bytes();
    const auto caret = area()->send(SCI_GETCURRENTPOS);
    const auto anchor = area()->send(SCI_GETANCHOR);
    if (caret == anchor)
        return text.insert(caret, '|');
    text.insert(std::max(caret, anchor), caret > anchor ? ']' : '}');
    return text.insert(std::min(caret, anchor), caret > anchor ? '[' : '{');
}

void TestEditMenu::selectBlock(int anchorLine, int anchorColumn, int caretLine, int caretColumn) const
{
    const auto position = [this](int line, int column) { return area()->send(SCI_FINDCOLUMN, static_cast<Scintilla::uptr_t>(line), column); };
    area()->send(SCI_SETRECTANGULARSELECTIONANCHOR, static_cast<Scintilla::uptr_t>(position(anchorLine, anchorColumn)));
    area()->send(SCI_SETRECTANGULARSELECTIONCARET, static_cast<Scintilla::uptr_t>(position(caretLine, caretColumn)));
}

void TestEditMenu::theText_data()
{
    QTest::addColumn<Command>("command");
    QTest::addColumn<QByteArray>("before");
    QTest::addColumn<QByteArray>("after");
    const auto row = [](const char *name, Command command, const char *before, const char *after) {
        QTest::newRow(name) << command << QByteArray(before) << QByteArray(after);
    };
    using enum Command;
    row("indent", IncreaseLineIndent, "a\n  b|c\n", "a\n\t  b|c\n");
    row("indent at the text", IncreaseLineIndent, "|abc\n", "\t|abc\n");
    row("indent several", IncreaseLineIndent, "[a\n\nb\n]c\n", "[\ta\n\n\tb\n]c\n");
    row("indent, to the caret", IncreaseLineIndent, "x\n{a\nb}c\nd", "x\n{\ta\n\tbc}\nd");
    row("less", DecreaseLineIndent, "\t\ta|b", "\ta|b");
    row("less than one", DecreaseLineIndent, "  ab|", "ab|");
    row("less, none", DecreaseLineIndent, "ab|", "ab|");

    row("proper", ProperCase, "[don't STOP the \xC3\x89t\xC3\xA9 3rd, \xC3\xA9lan 'hello']", "[Don't Stop The \xC3\x89t\xC3\xA9 3rd, \xC3\x89lan 'Hello']");
    row("proper, curly apostrophe", ProperCase, "[l\xE2\x80\x99HOMME]", "[L\xE2\x80\x99homme]");
    row("proper blend", ProperCaseBlend, "{mcDONALD's eLF}", "{McDONALD's ELF}");
    row("proper, inside a word", ProperCase, "a[BC dE]f", "a[bc De]f");
    row("proper, nothing selected", ProperCase, "abc|", "abc|");
    row("sentence", SentenceCase, "[hELLO you. ARE 1.5 ok? yes\nno\r\n\r\nnew]", "[Hello you. Are 1.5 ok? Yes\nno\r\n\r\nNew]");
    row("sentence, no blank", SentenceCase, "[a.txt is. \"x\"]", "[A.txt is. \"X\"]");
    row("sentence blend", SentenceCaseBlend, "[see NASA. it flies]", "[See NASA. It flies]");
    row("invert", InvertCase, "[aBc \xC3\xA9\xC3\x89 1]", "[AbC \xC3\x89\xC3\xA9 1]");
    row("other sizes", InvertCase, "x[\xC4\xB1 a]b", "x[I A]b");  // a small letter of two bytes, its capital of one

    row("duplicate", DuplicateLine, "a\nb|c\nd", "a\nb|c\nbc\nd");
    row("duplicate the last", DuplicateLine, "a\r\nb|", "a\r\nb|\r\nb");
    row("duplicate several", DuplicateLine, "[a\nb\n]c", "[a\nb\n]a\nb\nc");
    row("duplicates", RemoveDuplicateLines, "b\nA\nb\na\na \nA|", "b\nA\na\na |");
    row("duplicates, selected", RemoveDuplicateLines, "a\n[a\nb\na\nb\n]b\n", "a\n[a\nb\n]b\n");
    row("duplicates, line endings", RemoveDuplicateLines, "|a\r\na\na", "|a");
    row("consecutive", RemoveConsecutiveDuplicateLines, "|a\na\nb\na\na\n", "|a\nb\na\n");
    row("join", JoinLines, "[a\nb \nc\n  d\n\ne\n]f", "[a b c  d e\n]f");
    row("join to the caret", JoinLines, "x{a\r\nb}c\r\nd", "{xa bc}\r\nd");
    row("join one", JoinLines, "[a]\nb", "[a]\nb");
    row("up", MoveLineUp, "a\nb|c\nd", "b|c\na\nd");
    row("up, the last", MoveLineUp, "a\r\nb|", "b|\r\na");
    row("up, several", MoveLineUp, "a\nb[b\nc\n]d\n", "b[b\nc\n]a\nd\n");
    row("up, the first", MoveLineUp, "a|\nb", "a|\nb");
    row("up, behind the last line", MoveLineUp, "a\nb\n|", "a\nb\n|");
    row("down", MoveLineDown, "{a\nb}x\nc", "c\n{a\nb}x");
    row("down, at the end", MoveLineDown, "a\nb|\n", "a\nb|\n");
    row("empty lines", RemoveEmptyLines, "\na\n\n \n|b\n\n", "a\n \n|b\n");
    row("blank lines", RemoveBlankLines, "\na\n\n \t\n|b\n  ", "a\n|b");
    row("empty lines, selected", RemoveEmptyLines, "\n[\na\n\n]\n", "\n[a\n]\n");
    row("only empty lines", RemoveEmptyLines, "\n\n|\n", "|");
    row("above", InsertLineAbove, "a\r\nb|b", "a\r\n|\r\nbb");
    row("below", InsertLineBelow, "a\nb|b", "a\nbb\n|");
    row("below several", InsertLineBelow, "[a\nb\n]c", "a\nb\n|\nc");
    row("reverse", ReverseLines, "a\nb|b\nc", "c\nb|b\na");
    row("reverse, selected", ReverseLines, "a\n[b\nc\n]d\n", "a\n[c\nb\n]d\n");
    row("split nothing", SplitLines, "a b|\n", "a b|\n");

    row("characters", SortCharacterAscending, "|b\na\n\xC3\xA9\nB\n\n", "\nB\na\n|b\n\xC3\xA9\n");
    row("characters down", SortCharacterDescending, "|a\nb\nB", "b\n|a\nB");
    row("ignoring case", SortCharacterIgnoringCaseAscending, "b\nB\na\nA|", "a\nA|\nb\nB");
    row("ignoring case down", SortCharacterIgnoringCaseDescending, "|a\nA\nb", "b\n|a\nA");
    row("selected", SortCharacterAscending, "z\n[c\nb]b\na", "z\n[bb\nc]\na");
    row("one selected", SortCharacterAscending, "z\n[c\n]a", "z\n[c\n]a");
    row("integers", SortIntegersAscending, "|file10\nfile2\nfile002b\nfile2a\n-5\n3\n-10\n", "-10\n-5\n3\nfile2\nfile2a\nfile002b\n|file10\n");
    row("integers, large", SortIntegersDescending, "|9\n123456789012345678901234567890\n10", "123456789012345678901234567890\n10\n|9");
    row("comma", SortDecimalCommaAscending, "|1,5 x\n\n-2,25\n1,25\n10\n +1,250\n", "\n-2,25\n1,25\n +1,250\n|1,5 x\n10\n");
    row("dot", SortDecimalDotDescending, "|1.5\n.75\n\n-0.0\n0\n-3", "\n|1.5\n.75\n-0.0\n0\n-3");
    row("length", SortLengthAscending, "|abc\n\xC3\xA9\xC3\xA9\na", "a\n\xC3\xA9\xC3\xA9\n|abc");
    row("length down", SortLengthDescending, "|a\nb\nabc", "abc\n|a\nb");

    row("trailing", TrimTrailing, "a \t\n b  |", "a\n b|");
    row("trailing, selected", TrimTrailing, "a \n[b ]\nc ", "a \n[b]\nc ");
    row("leading", TrimLeading, "  |a \n\tb", "|a \nb");
    row("both", TrimBoth, " a b \r\n\t|\r\n", "a b\r\n|\r\n");
    row("endings", EndingsToSpaces, "a\r\nb|c\nd\n", "a b|c d\n");
    row("endings, selected", EndingsToSpaces, "a\n[b\nc\n]d", "a\n[b c\n]d");
    row("both and endings", TrimBothAndEndingsToSpaces, "a \n  b| \n c", "a b| c");
    row("tabs", TabsToSpaces, "\ta\n\xC3\xA9\tb|\t", "    a\n\xC3\xA9   b|   ");
    row("spaces", SpacesToTabs, "     a b    c   d  e\nabc d|", "\t a b\tc\td  e\nabc d|");
    row("leading spaces", LeadingSpacesToTabs, "  \t  a    |b", "\t  a    |b");
}

void TestEditMenu::theText()
{
    QFETCH(const Command, command);
    QFETCH(const QByteArray, before);
    QFETCH(const QByteArray, after);
    area()->send(SCI_SETTABWIDTH, 4);
    area()->send(SCI_SETUSETABS, 1);
    put(before);
    const QByteArray old = document()->bytes();
    const QByteArray oldShown = shown();
    run(command);
    QCOMPARE(shown(), after);
    const bool isChanged = document()->bytes() != old;
    QCOMPARE(document()->isUnsaved(), isChanged);
    if (!isChanged) {
        QCOMPARE(shown(), oldShown);
        QCOMPARE(area()->send(SCI_CANUNDO), 0);
        return;
    }
    const QByteArray now = document()->bytes();
    area()->send(SCI_UNDO);
    QCOMPARE(document()->bytes(), old);
    QVERIFY(!document()->isUnsaved());
    area()->send(SCI_REDO);
    QCOMPARE(document()->bytes(), now);
}

void TestEditMenu::nothingToChange()
{
    put("\n\n[a\nb\n]");
    for (const Command command : {Command::SortCharacterAscending, Command::TrimBoth, Command::RemoveDuplicateLines, Command::RemoveEmptyLines, Command::TabsToSpaces})
        run(command);
    QCOMPARE(shown(), QByteArray("\n\n[a\nb\n]"));
    QVERIFY(!document()->isUnsaved() && area()->send(SCI_CANUNDO) == 0);
    put("b\na\n");
    area()->send(SCI_SETREADONLY, 1);
    run(Command::SortCharacterAscending);
    run(Command::DuplicateLine);
    QCOMPARE(document()->bytes(), QByteArray("b\na\n"));
    area()->send(SCI_SETREADONLY, 0);
}

void TestEditMenu::severalCaretsAndBlocks()
{
    put("b b\na a\n");
    selectBlock(0, 0, 1, 1);
    run(Command::DuplicateLine);
    run(Command::ReverseLines);
    run(Command::TrimBoth);
    QCOMPARE(document()->bytes(), QByteArray("b b\na a\n"));
    put("b b\na a\n");
    area()->send(SCI_SETSELECTION, 0, 1);
    area()->send(SCI_ADDSELECTION, 4, 5);
    run(Command::ReverseLines);
    QCOMPARE(document()->bytes(), QByteArray("b b\na a\n"));
    run(Command::InvertCase);
    QCOMPARE(document()->bytes(), QByteArray("B b\nA a\n"));
    QCOMPARE(area()->send(SCI_GETSELECTIONS), 2);
    QCOMPARE(area()->send(SCI_GETSELECTIONNCARET, 0), 0);
    QCOMPARE(area()->send(SCI_GETSELECTIONNANCHOR, 1), 5);
}

void TestEditMenu::theCaseOfABlock()
{
    put("xabc def\nxab\nxghi jkl\n");
    selectBlock(0, 1, 2, 6);
    run(Command::ProperCase);
    QCOMPARE(document()->bytes(), QByteArray("xabc Def\nxab\nxghi Jkl\n"));
    run(Command::InvertCase);
    QCOMPARE(document()->bytes(), QByteArray("xABC def\nxAB\nxGHI jkl\n"));
    QVERIFY(area()->send(SCI_SELECTIONISRECTANGLE) != 0);
    QCOMPARE(area()->send(SCI_GETRECTANGULARSELECTIONANCHOR), 1);
    QCOMPARE(area()->send(SCI_GETCOLUMN, static_cast<Scintilla::uptr_t>(area()->send(SCI_GETRECTANGULARSELECTIONCARET))), 6);
}

void TestEditMenu::theBlockDecidesTheOrder()
{
    put("top\na 10 x\nb 9 yy\nc\nd 9 a\nend");
    selectBlock(4, 4, 1, 2);
    run(Command::SortIntegersAscending);
    QCOMPARE(document()->bytes(), QByteArray("top\nc\nb 9 yy\nd 9 a\na 10 x\nend"));
    QVERIFY(area()->send(SCI_SELECTIONISRECTANGLE) != 0);
    QCOMPARE(area()->send(SCI_GETSELECTIONS), 4);
    run(Command::SortDecimalDotDescending);
    QCOMPARE(document()->bytes(), QByteArray("top\nc\na 10 x\nb 9 yy\nd 9 a\nend"));
    selectBlock(1, 1, 4, 1);  // no column at all
    run(Command::SortCharacterAscending);
    QCOMPARE(document()->bytes(), QByteArray("top\nc\na 10 x\nb 9 yy\nd 9 a\nend"));
}

void TestEditMenu::aLineWithoutANumberStopsTheSort()
{
    put("x\n[2\n\n1\nthree\n0\n]");
    run(Command::SortDecimalDotAscending);
    QCOMPARE(shown(), QByteArray("x\n[2\n\n1\nthree\n0\n]"));
    QCOMPARE(m_window->statusBar()->currentMessage(), QString("Line 5 has no number. Nothing was sorted."));
}

void TestEditMenu::randomKeepsEveryLine()
{
    QByteArrayList lines;
    for (int line = 100; line < 200; ++line)
        lines += QByteArray::number(line);
    const QByteArray before = lines.join('\n');
    put(before);
    run(Command::RandomizeLines);
    QVERIFY(document()->bytes() != before);
    run(Command::SortCharacterAscending);
    QCOMPARE(document()->bytes(), before);
    run(Command::SortLocaleDescending);
    run(Command::ReverseLines);
    QCOMPARE(document()->bytes(), before);
    put("[" + QByteArray("abcdefghij").repeated(10) + "]");
    run(Command::RandomCase);
    const QByteArray now = document()->bytes();
    QVERIFY(now.toLower() == QByteArray("abcdefghij").repeated(10) && now != now.toLower() && now != now.toUpper());
}

void TestEditMenu::splitAtTheWidthOfTheWindow()
{
    const QByteArray line = "\tsome words of a line " + QByteArray("that goes on and on ").repeated(20) + "end";
    put("first\n" + line + "|\nlast\n");
    run(Command::SplitLines);
    const QByteArrayList parts = document()->bytes().split('\n');
    QVERIFY(parts.size() > 5);
    QCOMPARE(parts.first(), QByteArray("first"));
    QCOMPARE(parts[parts.size() - 2], QByteArray("last"));
    QVERIFY(shown().endsWith("end|\nlast\n"));
    const int width = area()->viewport()->width();
    for (int part = 1; part < static_cast<int>(parts.size()) - 3; ++part) {
        QVERIFY(parts[part].endsWith(' ') && !parts[part + 1].startsWith(' '));
        const auto end = area()->send(SCI_GETLINEENDPOSITION, static_cast<Scintilla::uptr_t>(part)) - 1;
        const auto wide = area()->send(SCI_POINTXFROMPOSITION, 0, end);
        QVERIFY2(wide <= width && wide > width - 80, qPrintable(QString("%1 of %2").arg(wide).arg(width)));
    }
    // The way back is Join Lines.
    area()->send(SCI_SETSELECTION, static_cast<Scintilla::uptr_t>(area()->send(SCI_POSITIONFROMLINE, 1)), area()->send(SCI_GETLINEENDPOSITION, static_cast<Scintilla::uptr_t>(parts.size() - 3)));
    run(Command::JoinLines);
    QCOMPARE(document()->bytes(), "first\n" + line + "\nlast\n");

    area()->send(SCI_SETEDGEMODE, EDGE_MULTILINE);
    area()->send(SCI_MULTIEDGEADDLINE, 5, 0);
    area()->send(SCI_MULTIEDGEADDLINE, 10, 0);
    put("[  aaa bbb ccc d\xC3\xA9\n" "abcdefghijklmnop qr\nshort]\r\nx y z a b c d e f");
    run(Command::SplitLines);
    QCOMPARE(shown(), QByteArray("[  aaa bbb \nccc d\xC3\xA9\nabcdefghijklmnop \nqr\nshort]\r\nx y z a b c d e f"));
}

void TestEditMenu::bookmarksStayWithTheirLines()
{
    using bookmarks::Line;
    const auto marks = [this] { return bookmarks::lines(area()); };
    const auto is = [&marks](std::vector<Line> lines) { return marks() == lines; };
    put("d\nc\nb\na\nz");
    bookmarks::add(area(), {0, 2, 4});  // d, b and z
    run(Command::SortCharacterAscending);
    QVERIFY(is({1, 3, 4}));
    area()->send(SCI_UNDO);
    QVERIFY(is({0, 2, 4}));
    bookmarks::toggleAt(area(), 1);  // c
    area()->send(SCI_REDO);
    QVERIFY(is({1, 2, 3, 4}));
    area()->send(SCI_UNDO);
    QVERIFY(is({0, 1, 2, 4}));

    put("a\na\nb\n\nc");
    bookmarks::clear(area());
    bookmarks::add(area(), {1, 2, 4});
    run(Command::RemoveDuplicateLines);
    QVERIFY(is({1, 3}));  // b and c; the second a is gone, and the first had none
    area()->send(SCI_UNDO);
    QVERIFY(is({1, 2, 4}));
    area()->send(SCI_REDO);
    QVERIFY(is({1, 3}));
    run(Command::RemoveEmptyLines);
    QVERIFY(is({1, 2}));
    area()->send(SCI_SETEMPTYSELECTION, 2);
    run(Command::InsertLineAbove);
    QVERIFY(is({2, 3}));
    run(Command::DuplicateLine);
    QVERIFY(is({3, 4}));
    run(Command::EndingsToSpaces);
    QVERIFY(is({0}));
    area()->send(SCI_UNDO);
    area()->send(SCI_UNDO);
    area()->send(SCI_UNDO);
    QCOMPARE(document()->bytes(), QByteArray("a\nb\nc"));

    put(" a\n b\n[ c\n d\n]");
    bookmarks::clear(area());
    bookmarks::add(area(), {1, 2});
    run(Command::MoveLineUp);
    QCOMPARE(shown(), QByteArray(" a\n[ c\n d\n] b\n"));
    QVERIFY(is({1, 3}));
    run(Command::TrimLeading);
    run(Command::IncreaseLineIndent);
    area()->send(SCI_SELECTALL);
    run(Command::InvertCase);
    QVERIFY(is({1, 3}));
    area()->send(SCI_UNDO);
    QVERIFY(is({1, 3}));
}

void TestEditMenu::manyLinesAtOnce()
{
    const QByteArray text = QByteArray(" a \n").repeated(30'000);
    put(text);
    bookmarks::add(area(), {5, 20'000});
    area()->send(SCI_GOTOLINE, 20'000);
    run(Command::TrimBoth);
    QCOMPARE(document()->bytes(), QByteArray("a\n").repeated(30'000));
    area()->send(SCI_SELECTALL);
    run(Command::InvertCase);
    QCOMPARE(document()->bytes(), QByteArray("A\n").repeated(30'000));
    QVERIFY(bookmarks::lines(area()) == std::vector<bookmarks::Line>({5, 20'000}));
    QCOMPARE(area()->send(SCI_GETSELECTIONEND), 60'000);
    area()->send(SCI_UNDO);
    area()->send(SCI_UNDO);
    QCOMPARE(document()->bytes(), text);
    QVERIFY(bookmarks::lines(area()) == std::vector<bookmarks::Line>({5, 20'000}));
}

void TestEditMenu::theViewStays()
{
    QByteArray text;
    for (int line = 999; line >= 100; --line)
        text += QByteArray::number(line) + " \n";
    put(text);
    area()->send(SCI_GOTOLINE, 500);
    area()->send(SCI_SETFIRSTVISIBLELINE, 490);
    for (const Command command : {Command::SortCharacterAscending, Command::TrimTrailing, Command::DuplicateLine}) {
        run(command);
        QCOMPARE(area()->send(SCI_GETFIRSTVISIBLELINE), 490);
    }
}

void TestEditMenu::theShortcuts()
{
    put("b\na|\nc d");
    area()->setFocus();
    QTest::keyClick(area(), Qt::Key_Up, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(shown(), QByteArray("a|\nb\nc d"));
    QTest::keyClick(area(), Qt::Key_Down, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(shown(), QByteArray("b\na|\nc d"));
    QTest::keyClick(area(), Qt::Key_Return, Qt::ControlModifier | Qt::AltModifier);
    QCOMPARE(shown(), QByteArray("b\n|\na\nc d"));
    area()->send(SCI_SELECTALL);
    QTest::keyClick(area(), Qt::Key_J, Qt::ControlModifier);
    QCOMPARE(document()->bytes(), QByteArray("b a c d"));
    QTest::keyClick(area(), Qt::Key_U, Qt::AltModifier);
    QCOMPARE(document()->bytes(), QByteArray("B A C D"));
    QTest::keyClick(area(), Qt::Key_U, Qt::ControlModifier | Qt::AltModifier);
    QCOMPARE(document()->bytes(), QByteArray("B a c d"));
    QTest::keyClick(area(), Qt::Key_I, Qt::ControlModifier);
    QCOMPARE(document()->bytes(), QByteArray("B a c d"));
}

QTEST_MAIN(TestEditMenu)
#include "test_edit_menu.moc"
