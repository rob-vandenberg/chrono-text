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
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/encodings.h"
#include "documents/file_commands.h"
#include "main_window.h"
#include "menu_table.h"
#include "search/find_window.h"
#include "search/finder.h"
#include "search/history_field.h"
#include "search/match_background.h"
#include "search/regular_expression.h"
#include "search/text_replace.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QLocale>
#include <QCheckBox>
#include <QFile>
#include <QMenu>
#include <QPushButton>
#include <QRadioButton>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QToolTip>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_regular_expressions.cpp 1.2.172

// --- Version history ----------------------------------------------------
// v1.2.172: Also runs on Windows
// v1.0.133: Uses the Chrono C++ library
// v0.1.51: Groups and conditions in the replacement
// v0.1.50: Initial release

using namespace chrono_text;

using text_search::Range;

// The search mode Regular expression: what it finds, what it puts in, and that Undo brings back exactly the text of before.
class TestRegularExpressions : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void finding_data();
    void finding();
    void itsOptions();
    void whatDoesntGoWithItIsGrey();
    void aGreyTickDoesntCount();
    void searchingBackwardIsRefused();
    void anEmptyMatchIsAPlace();
    void aWrongExpressionIsTold();
    void replaceAll_data();
    void replaceAll();
    void replacingOneByOne();
    void aConditionWithEveryButton();
    void replacingEmptyMatchesOneByOne();
    void inASelection();
    void theEncodingCounts();
    void everyTabHasItsOwnUndo();
    void anExpressionThatNeverEndsStops();
    void countingGoesOnBesideTheProgram();
    void matchesHaveABackground();
    void itIsKeptForTheNextStart();
    void manyMatchesStayUsable();

private:
    void startProgram();
    FindWindow *window() const { return m_window->finder()->window(); }
    DocumentTabs *tabs() const { return m_window->documentTabs(); }
    ScintillaEditBase *area() const { return m_window->textArea(); }
    Scintilla::sptr_t ask(unsigned int message, Scintilla::uptr_t first = 0, Scintilla::sptr_t second = 0) const { return area()->send(message, first, second); }
    void write(const QByteArray &text) const { tabs()->current()->setTextFromFile(text); }
    QByteArray text() const { return tabs()->current()->bytes(); }
    void select(Scintilla::uptr_t anchor, Scintilla::sptr_t caret) const
    {
        ask(SCI_SETSEL, anchor, caret);
        area()->repaint();  // the window hears of a selection when it is painted
    }
    Range selected() const { return text_search::selection(area()); }
    QString message() const { return window()->result()->message(); }
    template<typename Button> Button *button(const QString &text) const
    {
        for (Button *each : window()->findChildren<Button *>()) {
            if (each->text().remove('&') == text)
                return each;
        }
        qFatal("%s", qPrintable(text));
    }
    HistoryField *field(const char *name) const { return window()->findChild<HistoryField *>(name); }
    void press(const QString &text) const { button<QPushButton>(text)->click(); }
    void tick(const QString &text, bool isOn) const { button<QCheckBox>(text)->setChecked(isOn); }
    void open(const QString &what, const QString &with) const
    {
        m_window->actionFor(Command::Replace)->trigger();
        field("findWhat")->setText(what);
        field("replaceWith")->setText(with);
        button<QRadioButton>("Regular expression")->setChecked(true);
    }
    // What one Undo brings back, and Redo after it.
    void checkUndo(const QByteArray &before) const
    {
        const QByteArray after = text();
        ask(SCI_UNDO);
        QCOMPARE(text(), before);
        QCOMPARE(ask(SCI_CANUNDO), 0);
        QVERIFY(!tabs()->current()->isUnsaved());
        ask(SCI_REDO);
        QCOMPARE(text(), after);
        QCOMPARE(ask(SCI_CANREDO), 0);
        ask(SCI_UNDO);
    }
    Document *openFile(const QString &name, const QByteArray &bytes) const
    {
        QFile file(m_folder->filePath(name));
        if (!file.open(QIODevice::WriteOnly))
            qFatal("%s", qPrintable(name));
        file.write(bytes);
        file.close();
        return m_window->fileCommands()->openPath(file.fileName());
    }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
};

void TestRegularExpressions::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    setUpApplication();
}

void TestRegularExpressions::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    startProgram();
}

void TestRegularExpressions::cleanup()
{
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
    setProgramScale(100);
}

void TestRegularExpressions::startProgram()
{
    m_window.reset();
    m_appearance.reset();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.conf"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), m_folder->filePath("backup"));
    m_window->fileCommands()->setAsker([](QWidget *, const Question &question) { return question.answers.front(); });
    m_window->finder()->setAsker([](QWidget *, const Question &) { return Answer::Yes; });
    m_window->resize(900, 600);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
    QCoreApplication::processEvents();
}

void TestRegularExpressions::finding_data()
{
    QTest::addColumn<QByteArray>("searched");
    QTest::addColumn<QString>("expression");
    QTest::addColumn<QByteArrayList>("matches");
    const auto row = [](const char *name, const QByteArray &searched, const QString &expression, const QByteArrayList &matches) {
        QTest::newRow(name) << searched << expression << matches;
    };
    row("capitals of every alphabet", "ÜBER über ЖУК жук", "über|жук", {"ÜBER", "über", "ЖУК", "жук"});
    row("letters of every alphabet", "café Жук 日本 _x1 😀", "\\w+", {"café", "Жук", "日本", "_x1"});
    row("a range of letters", "ΑΒΓ abc", "[α-ω]+", {"ΑΒΓ"});
    row("a dot is a character", "€é😀", ".", {"€", "é", "😀"});
    row("a word border", "été aéb", "\\bé\\w*", {"été"});
    row("a character by its number", "a€", "\\x{20AC}", {"€"});
    row("every line", "one\r\ntwo\n\nthree\r\n", "^.+$", {"one", "two", "three"});
    row("every kind of line ending", "a\r\nb\nc\rd", "\\R", {"\r\n", "\n", "\r"});
    row("looking behind", "ab bb €b", "(?<=a|€)b", {"b", "b"});
    row("looking ahead", "ab ac", "a(?=c)", {"a"});
    row("what was found before", "abab éÉ", "(ab|é)\\1", {"abab", "éÉ"});
    row("a named group", "abab", "(?<two>ab)\\k<two>", {"abab"});
    row("the shortest", "<a><b>", "<.+?>", {"<a>", "<b>"});
    row("nothing but places", "ab\ncd", "^", {"", ""});
    row("no empty one behind a match", "ab\r\ncd", ".*", {"ab", "cd"});
    row("a byte that is no character", "a\xFFz", "a(.)z", {"a\xFFz"});
    row("the begin and the end of the text", "a\na\na", "\\Aa|a\\z", {"a", "a"});
    row("comments and switches", "AB", "(?-i)ab|(?i)AB", {"AB"});
}

void TestRegularExpressions::finding()
{
    QFETCH(QByteArray, searched);
    QFETCH(QString, expression);
    QFETCH(QByteArrayList, matches);
    const RegularExpression regular(expression, false, false);
    QVERIFY2(regular.isValid(), qPrintable(regular.error()));
    const text_search::TextPart whole{searched.constData(), {0, searched.size()}, searched.size()};
    QByteArrayList found;
    text_search::Manner manner;
    text_search::Position from = 0;
    while (const auto match = regular.find(whole, {from, searched.size()}, manner)) {
        found += searched.mid(match->range.start, match->range.end - match->range.start);
        from = match->range.end;
        manner.mayBeEmptyAtStart = false;
    }
    QCOMPARE(found, matches);
}

void TestRegularExpressions::itsOptions()
{
    write("one two\nONE");
    open("one.*", "");
    press("Count");
    QCOMPARE(message(), QString("Count: 2 matches in entire file"));
    tick("Match case", true);
    press("Count");
    QCOMPARE(message(), QString("Count: 1 match in entire file"));
    tick("Match case", false);
    tick(". matches newline", true);
    press("Count");
    QCOMPARE(message(), QString("Count: 1 match in entire file"));
    press("Find Next");
    QCOMPARE(selected(), (Range{0, 11}));
}

void TestRegularExpressions::whatDoesntGoWithItIsGrey()
{
    open("a", "");
    QVERIFY(button<QCheckBox>(". matches newline")->isEnabled());
    QVERIFY(!button<QCheckBox>("Backward direction")->isEnabled());
    QVERIFY(!button<QCheckBox>("Match whole word only")->isEnabled());
    button<QRadioButton>("Normal")->setChecked(true);
    QVERIFY(!button<QCheckBox>(". matches newline")->isEnabled());
    QVERIFY(button<QCheckBox>("Backward direction")->isEnabled());
    QVERIFY(button<QCheckBox>("Match whole word only")->isEnabled());
}

void TestRegularExpressions::aGreyTickDoesntCount()
{
    write("cats cat");
    open("cat", "x");
    button<QRadioButton>("Normal")->setChecked(true);
    tick("Backward direction", true);
    tick("Match whole word only", true);
    button<QRadioButton>("Regular expression")->setChecked(true);
    press("Count");
    QCOMPARE(message(), QString("Count: 2 matches in entire file"));
    press("Find Next");
    QCOMPARE(selected(), (Range{0, 3}));
    press("Replace");
    QCOMPARE(text(), QByteArray("xs cat"));
    QCOMPARE(selected(), (Range{3, 6}));
}

void TestRegularExpressions::searchingBackwardIsRefused()
{
    QStringList asked;
    m_window->finder()->setAsker([&asked](QWidget *, const Question &question) {
        asked += question.text;
        return Answer::Ok;
    });
    write("aaa");
    open("a", "");
    select(2, 2);
    m_window->actionFor(Command::FindPrevious)->trigger();
    QCOMPARE(asked, QStringList{"Searching backward isn't possible with a regular expression, because the results could be wrong."});
    QCOMPARE(selected(), (Range{2, 2}));
    QTest::keyClick(window(), Qt::Key_Return, Qt::ShiftModifier);
    QCOMPARE(asked.size(), 2);
    m_window->actionFor(Command::FindNext)->trigger();
    QCOMPARE(asked.size(), 2);
    QCOMPARE(selected(), (Range{2, 3}));
}

void TestRegularExpressions::anEmptyMatchIsAPlace()
{
    write("ab\ncd\nef");
    open("^", "");
    press("Find Next");  // the caret stands there, but nothing was found there yet
    QCOMPARE(selected(), (Range{0, 0}));
    QTRY_COMPARE(QToolTip::text(), QString("zero length match"));
    press("Find Next");
    QCOMPARE(selected(), (Range{3, 3}));
    press("Find Next");
    QCOMPARE(selected(), (Range{6, 6}));
    QCOMPARE(message(), QString());
    press("Find Next");
    QCOMPARE(selected(), (Range{0, 0}));
    QCOMPARE(message(), QString("Find: Reached document end, first occurrence from the top found."));
    QToolTip::hideText();
}

void TestRegularExpressions::aWrongExpressionIsTold()
{
    write("(a (a");
    open("(a", "x");
    for (const char *action : {"Find Next", "Count", "Replace", "Replace All", "Replace All in All Opened Documents"}) {
        window()->result()->clearMessage();
        press(action);
        QCOMPARE(message(), QString("Find: Invalid regular expression"));
        QVERIFY2(window()->result()->toolTip().contains("parenthesis"), qPrintable(window()->result()->toolTip()));
        QCOMPARE(text(), QByteArray("(a (a"));
    }
    for (const char *wrong : {"*", "[z-a]", "a{3,2}", "(?<=a+)b", "\\", "(?<n", "[[:nothing:]]"}) {
        field("findWhat")->setText(wrong);
        press("Find Next");
        QVERIFY2(message() == QString("Find: Invalid regular expression"), wrong);
    }
}

void TestRegularExpressions::replaceAll_data()
{
    QTest::addColumn<QByteArray>("before");
    QTest::addColumn<QString>("what");
    QTest::addColumn<QString>("with");
    QTest::addColumn<QByteArray>("after");
    QTest::addColumn<int>("matches");
    const auto row = [](const char *name, const QByteArray &before, const QString &what, const QString &with, const QByteArray &after, int matches) {
        QTest::newRow(name) << before << what << with << after << matches;
    };
    row("groups", "one two three four", "(\\w+) (\\w+)", "$2 \\1", "two one four three", 2);
    row("all the text and a long number", "ab", "(a)(b)", "[$&${2}0$1]", "[abb0a]", 1);
    row("a named group", "één twee", "(?<first>\\w+) (?<second>\\w+)", "$+{second}, $+{first}", "twee, één", 1);
    row("capitals and small letters", "élan VITAL", "(\\w)(\\w*) (\\w+)", "\\u$1$2 \\U$2\\E \\L$3\\E \\l$3", "Élan LAN vital vITAL", 1);
    row("signs", "a;b", ";", "\\t\\r\\n\\x{20AC}", "a\t\r\n€b", 1);
    row("not a code", "a", "a", "& : [x] {y}", "& : [x] {y}", 1);
    // Groups and conditions; `(a)|(b)` finds an a or a b, so that one of the two groups is always empty.
    row("a group isn't put in", "a", "a", "(x) (y)", "x y", 1);
    row("signs of a group as they are", "a", "a", "\\(x\\) y\\?1\\:z", "(x) y?1:z", 1);
    row("a condition", "ab", "(a)|(b)", "?1yes:no", "yesno", 2);
    row("a condition up to its group", "ab", "(a)|(b)", "<(?1yes:no)>", "<yes><no>", 2);
    row("a condition without a second part", "ab", "(a)|(b)", "<(?1yes)>", "<yes><>", 2);
    row("a condition on a number in braces", "ab", "(a)|(b)", "(?{1}1:2)", "12", 2);
    row("a condition on a name", "ab", "(?<first>a)|(b)", "(?{first}yes:no)", "yesno", 2);
    row("codes in a condition", "ab", "(a)|(b)", "(?2[$2]:$1\\:)", "a:[b]", 2);
    row("a condition in a condition", "abc", "(a)|(b)|c", "(?1one:(?2two:three))", "onetwothree", 3);
    row("groups in a condition", "ab", "(a)|(b)", "(?1(x)(y):((z)))!", "xy!z!", 2);
    row("an unfinished group", "ab", "a", "(x", "xb", 1);
    row("only the begin of a group", "ab", "a", "(", "b", 1);
    row("only the end of a group", "ab", "a", "x)y", "xb", 1);
    row("an unfinished condition", "ab", "(a)|(b)", "?1yes", "yes", 2);
    row("an unfinished condition in a group", "ab", "(a)|(b)", "<(?1yes:no", "<yes<no", 2);
    row("a condition without parts", "ab", "(a)|(b)", "<?1", "<<", 2);
    row("an unfinished name", "ab", "(?<first>a)", "?{first", "?{firstb", 1);
    row("a name that isn't there", "ab", "a", "?{other}x", "?{other}xb", 1);
    row("a question mark alone", "ab", "a", "why?", "why?b", 1);
    row("groups in each other", "ab", "a", QString(30, '(') + "x" + QString(30, ')'), "xb", 1);
    row("nothing instead", "a1b22", "\\d+", "", "ab", 2);
    row("in front of every line", "one\r\ntwo\n\nthree", "^", "> ", "> one\r\n> two\n> \n> three", 4);
    row("behind every line", "one\r\ntwo\n\nthree\r\n", "$", ";", "one;\r\ntwo;\n;\nthree;\r\n;", 5);
    row("around every word", "a béé", "\\b", "|", "|a| |béé|", 4);
    row("empty ones between others", "xaby", "a|(?=y)", "-", "x-b-y", 2);
    row("a whole line once", "one\r\ntwo", ".*", "[$&]", "[one]\r\n[two]", 2);
    row("the empty text", "", "^", "new", "new", 1);
    row("other line endings", "a\r\nb\rc\n", "\\R", "\\n", "a\nb\nc\n", 3);
    row("no line endings", "a\r\nb\r\n\r\n", "\\r\\n", "", "ab", 3);
    row("empty lines", "a\n\n\nb\n", "^\\n", "", "a\nb\n", 2);
    row("only the end of a line ending", "a\r\nb", "\\n", "", "a\rb", 1);
    row("the old text counts", "aaa", "^a", "", "aa", 1);
    row("what came in isn't searched", "ab", "a|b", "ab", "abab", 2);
    row("a byte that is no character", "a\xFFz", "(.)z", "$1$1", "a\xFF\xFF", 1);
    row("nothing found", "abc", "\\d", "x", "abc", 0);
}

void TestRegularExpressions::replaceAll()
{
    QFETCH(QByteArray, before);
    QFETCH(QString, what);
    QFETCH(QString, with);
    QFETCH(QByteArray, after);
    QFETCH(int, matches);
    write(before);
    open(what, with);
    press("Count");
    QVERIFY2(message().startsWith(QString("Count: %1 match").arg(matches)), qPrintable(message()));  // the two always agree
    press("Replace All");
    QCOMPARE(text(), after);
    QCOMPARE(message(), matches == 1 ? QString("Replace All: 1 occurrence was replaced")
                                     : QString("Replace All: %1 occurrences were replaced").arg(matches));
    if (matches == 0)
        QCOMPARE(ask(SCI_CANUNDO), 0);
    else
        checkUndo(before);
}

void TestRegularExpressions::replacingOneByOne()
{
    const QByteArray before = "id=1, id=22";
    write(before);
    open("id=(\\d+)", "$1");
    press("Replace");  // only shows it
    QCOMPARE(text(), before);
    QCOMPARE(selected(), (Range{0, 4}));
    press("Replace");
    QCOMPARE(text(), QByteArray("1, id=22"));
    QCOMPARE(selected(), (Range{3, 8}));
    QCOMPARE(message(), QString("Replace: 1 occurrence was replaced. The next occurrence found."));
    press("Replace");
    QCOMPARE(text(), QByteArray("1, 22"));
    QCOMPARE(message(), QString("Replace: 1 occurrence was replaced. No more occurrences were found."));
    ask(SCI_UNDO);
    QCOMPARE(text(), QByteArray("1, id=22"));
    ask(SCI_UNDO);
    QCOMPARE(text(), before);
    QCOMPARE(ask(SCI_CANUNDO), 0);
    QVERIFY(!tabs()->current()->isUnsaved());

    // What stands behind the match counts too, and so does what stood before it.
    write("ab ac");
    open("(?<=a)c|a(?=c)", "x");
    press("Find Next");
    QCOMPARE(selected(), (Range{3, 4}));
    press("Replace");
    QCOMPARE(text(), QByteArray("ab xc"));
}

void TestRegularExpressions::aConditionWithEveryButton()
{
    const QByteArray before = "ab";
    write(before);
    open("(a)|(b)", "(?1yes:no)");
    press("Replace");
    press("Replace");
    QCOMPARE(text(), QByteArray("yesb"));
    press("Replace");
    QCOMPARE(text(), QByteArray("yesno"));
    ask(SCI_UNDO);
    ask(SCI_UNDO);
    QCOMPARE(text(), before);
    press("Replace All in All Opened Documents");
    QCOMPARE(text(), QByteArray("yesno"));
    checkUndo(before);
    // Deeper than about a hundred the library takes the signs as they are; it comes to an end and Undo works.
    field("findWhat")->setText("a");
    field("replaceWith")->setText(QString("(?1").repeated(10000) + "x");
    press("Replace All");
    QVERIFY(text().endsWith("b") && text() != before);
    checkUndo(before);
    field("replaceWith")->setText("(?1yes:no)");
    // In the other modes these signs are ordinary ones.
    field("findWhat")->setText("a");
    for (const char *mode : {"Normal", "Extended (\\n, \\r, \\t, \\0, \\x...)"}) {
        button<QRadioButton>(mode)->setChecked(true);
        press("Replace All");
        QCOMPARE(text(), QByteArray("(?1yes:no)b"));
        checkUndo(before);
    }
}

void TestRegularExpressions::replacingEmptyMatchesOneByOne()
{
    const QByteArray before = "ab\r\n\r\ncd";
    write(before);
    open("$", ";");
    tick("Wrap around", false);
    press("Replace");
    QCOMPARE(text(), before);
    QCOMPARE(selected(), (Range{2, 2}));
    press("Replace");
    QCOMPARE(text(), QByteArray("ab;\r\n\r\ncd"));
    QCOMPARE(selected(), (Range{5, 5}));
    press("Replace");
    press("Replace");
    QCOMPARE(text(), QByteArray("ab;\r\n;\r\ncd;"));
    QCOMPARE(message(), QString("Replace: 1 occurrence was replaced. No more occurrences were found."));
    press("Replace");  // the caret stands behind it: nothing is left
    QCOMPARE(text(), QByteArray("ab;\r\n;\r\ncd;;").chopped(1));
    for (int undone = 0; undone < 3; ++undone)
        ask(SCI_UNDO);
    QCOMPARE(text(), before);
    QCOMPARE(ask(SCI_CANUNDO), 0);
    QToolTip::hideText();
}

void TestRegularExpressions::inASelection()
{
    const QByteArray before = "one\none\none\none\n";
    write(before);
    open("^", "> ");
    select(4, 11);
    tick("In selection", true);
    press("Count");
    QCOMPARE(message(), QString("Count: 2 matches in selected text"));
    press("Replace All");
    QCOMPARE(text(), QByteArray("one\n> one\n> one\none\n"));
    QCOMPARE(selected(), (Range{4, 15}));  // the same text, with what was put in
    checkUndo(before);

    // Its end is the end of a line only where the text has one.
    field("findWhat")->setText("$");
    field("replaceWith")->setText(";");
    select(4, 9);
    press("Replace All");
    QCOMPARE(text(), QByteArray("one\none;\none\none\n"));
    QCOMPARE(selected(), (Range{4, 10}));
    checkUndo(before);

    // A column: every line has its own part.
    field("findWhat")->setText("n(.)");
    field("replaceWith")->setText("$1");
    ask(SCI_SETRECTANGULARSELECTIONANCHOR, 1);
    ask(SCI_SETRECTANGULARSELECTIONCARET, 11);
    area()->repaint();
    press("Replace All");
    QCOMPARE(text(), QByteArray("oe\noe\noe\none\n"));
    checkUndo(before);
}

void TestRegularExpressions::theEncodingCounts()
{
    Document *document = openFile("ansi.txt", "caf\xE9 1\n");
    document->setEncoding("ANSI");
    const QByteArray before = document->bytes();
    open("\\d", "\\x{20AC}$&");  // the euro is in it
    press("Replace All");
    QCOMPARE(message(), QString("Replace All: 1 occurrence was replaced"));
    ask(SCI_UNDO);
    field("replaceWith")->setText("\\x{416}");
    press("Replace All");
    QCOMPARE(message(), QString("Replace: can't replace with non-ANSI text in ANSI document"));
    QCOMPARE(document->bytes(), before);
    press("Find Next");
    press("Replace");
    QCOMPARE(message(), QString("Replace: can't replace with non-ANSI text in ANSI document"));
    press("Replace All in All Opened Documents");
    QCOMPARE(message(), QString("Replace in Opened Files: 0 occurrences were replaced"));
    QVERIFY(window()->result()->toolTip().contains("ansi.txt"));
    QCOMPARE(document->bytes(), before);
    QCOMPARE(ask(SCI_CANUNDO), 0);
}

void TestRegularExpressions::everyTabHasItsOwnUndo()
{
    const QList<QByteArray> before{"a1\r\nb2\r\n", "c3\n", "nothing"};
    for (int index = 0; index < before.size(); ++index)
        openFile(QString("%1.txt").arg(index), before[index]);
    open("(\\w)(\\d)$", "$2$1");
    press("Replace All in All Opened Documents");
    QCOMPARE(message(), QString("Replace in Opened Files: 3 occurrences were replaced"));
    const QList<QByteArray> after{"1a\r\n2b\r\n", "3c\n", "nothing"};
    for (int index = 0; index < before.size(); ++index) {
        Document *document = tabs()->documents()[static_cast<std::size_t>(index)];
        tabs()->setCurrent(document);
        QCOMPARE(text(), after[index]);
        if (after[index] != before[index])
            ask(SCI_UNDO);
        QCOMPARE(text(), before[index]);
        QCOMPARE(ask(SCI_CANUNDO), 0);
    }
}

void TestRegularExpressions::anExpressionThatNeverEndsStops()
{
    // The last `b` makes it try every way to divide the others, which takes longer than anybody lives.
    const QByteArray before = "x " + QByteArray(60, 'a') + "b";
    write(before);
    const RegularExpression endless("x|(a+)+$", false, false);
    const auto canHold = [](const QByteArray &) { return true; };
    QElapsedTimer clock;
    clock.start();
    QVERIFY_THROWS_EXCEPTION(text_search::TakesTooLong,
                             text_replace::replaceAllMatches(area(), endless, "y", {{0, before.size()}}, canHold, QDeadlineTimer(200)));
    QVERIFY2(clock.elapsed() < 2000, qPrintable(QString::number(clock.elapsed())));
    QCOMPARE(text(), before);  // also the first match, which was found
    QCOMPARE(ask(SCI_CANUNDO), 0);

    // While it counts the program goes on; the next action stops it at once.
    open("(a+)+$", "y");
    clock.restart();
    press("Count");
    QCOMPARE(message(), QString("Count: counting..."));
    field("findWhat")->setText("a");
    press("Count");
    QCOMPARE(message(), QString("Count: 60 matches in entire file"));
    QVERIFY2(clock.elapsed() < 2000, qPrintable(QString::number(clock.elapsed())));

    field("findWhat")->setText("(a+)+$");
    clock.restart();
    press("Find Next");
    QCOMPARE(message(), QString("Find: This regular expression takes too long. The search was stopped."));
    QVERIFY2(clock.elapsed() < 8000, qPrintable(QString::number(clock.elapsed())));
    QCOMPARE(text(), before);
}

void TestRegularExpressions::countingGoesOnBesideTheProgram()
{
    write(QByteArray("a line of text with 1 number\n").repeated(300'000));
    open("\\d\\w*", "");
    press("Count");
    QTRY_COMPARE(message(), QString("Count: " + QLocale().toString(300000) + " matches in entire file"));
    // A change of the text stops it.
    press("Count");
    if (message() == QString("Count: counting...")) {
        ask(SCI_INSERTTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("x"));
        QCOMPARE(message(), QString());
    }
}

void TestRegularExpressions::matchesHaveABackground()
{
    write("one two\nthree\n");
    select(13, 13);
    open("t\\w+", "");
    const auto isShown = [this](int position) { return ask(SCI_INDICATORVALUEAT, MatchBackground::indicator, position) != 0; };
    QTRY_VERIFY(isShown(4) && isShown(6) && isShown(8) && isShown(12));
    QVERIFY(!isShown(0) && !isShown(7));
    field("findWhat")->setText("(t");  // while it is being typed it can be wrong
    QTRY_VERIFY(!isShown(4) && !isShown(8));
    field("findWhat")->setText("^");
    QTest::qWait(200);
    QVERIFY(!isShown(0));
}

void TestRegularExpressions::itIsKeptForTheNextStart()
{
    open("a+", "$&");
    tick(". matches newline", true);
    startProgram();
    m_window->actionFor(Command::Find)->trigger();
    QVERIFY(button<QRadioButton>("Regular expression")->isChecked());
    QVERIFY(button<QCheckBox>(". matches newline")->isChecked() && button<QCheckBox>(". matches newline")->isEnabled());
    QCOMPARE(field("findWhat")->text(), QString("a+"));
    QCOMPARE(field("replaceWith")->text(), QString("$&"));
}

void TestRegularExpressions::manyMatchesStayUsable()
{
    const QByteArray before = QByteArray("a cat and a line of text\n").repeated(100'000);
    write(before);
    open("(c)at", "$1ow");
    QElapsedTimer clock;
    clock.start();
    press("Replace All");
    QVERIFY2(clock.elapsed() < 5000, qPrintable(QString::number(clock.elapsed())));
    QCOMPARE(message(), QString("Replace All: " + QLocale().toString(100000) + " occurrences were replaced"));
    QCOMPARE(text(), QByteArray("a cow and a line of text\n").repeated(100'000));
    checkUndo(before);
}

QTEST_MAIN(TestRegularExpressions)
#include "test_regular_expressions.moc"
