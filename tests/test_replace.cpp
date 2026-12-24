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
#include <QToolButton>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_replace.cpp 1.2.172

// --- Version history ----------------------------------------------------
// v1.2.172: Also runs on Windows
// v1.0.133: Uses the Chrono C++ library
// v0.2.77: A file without write permission can be changed here
// v0.1.50: A selected match counts without Wrap around
// v0.1.49: Initial release

using namespace chrono_text;

using text_search::Range;

// Search › Replace...: its buttons, its messages, and that Undo brings back exactly the text of before.
class TestReplace : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void itOpensOnItsOwnTab();
    void theSwapButtonAndItsMenu();
    void theFirstClickShowsWhatWillBeReplaced();
    void replacingGoesAroundOrStops();
    void replacingBackward();
    void whatWasPutInIsNotNext();
    void replaceAll_data();
    void replaceAll();
    void whatWasPutInIsNeverSearched();
    void replaceAllWorksWhereItShould();
    void theSelectionCoversTheSameText();
    void theCaretAndTheScrollingStay();
    void undoIsOneStepApartFromTyping();
    void everyTabHasItsOwnUndo();
    void aTabThatWasNotShownKeepsItsPlace();
    void theQuestionCanBeRefused();
    void anEncodingThatCantHoldItRefuses();
    void aReadOnlyTextStays();
    void aTextThatWouldBeTooLargeStays();
    void withoutATextNothingHappens();
    void bothTextsAreKeptForTheNextStart();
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

void TestReplace::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    setUpApplication();
}

void TestReplace::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    startProgram();
}

void TestReplace::cleanup()
{
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
    setProgramScale(100);
}

void TestReplace::startProgram()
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

void TestReplace::itOpensOnItsOwnTab()
{
    write("one two");
    select(0, 3);
    QAction *action = m_window->actionFor(Command::Replace);
    QVERIFY(action->isEnabled());
    QCOMPARE(action->shortcut(), QKeySequence("Ctrl+H"));
    action->trigger();
    QCOMPARE(window()->tab(), FindWindow::Tab::Replace);
    QCOMPARE(window()->windowTitle(), QString("Replace"));
    QCOMPARE(field("findWhat")->text(), QString("one"));
    QVERIFY(field("replaceWith")->isVisible() && field("replaceWith")->isEnabled());
    for (const char *name : {"Replace", "Replace All", "Replace All in All Opened Documents"})
        QVERIFY2(button<QPushButton>(name)->isVisible() && button<QPushButton>(name)->isEnabled(), name);
    // In the window the key goes from one tab to the other, and everything stays.
    field("findWhat")->setText("two");
    field("replaceWith")->setText("three");
    QTRY_VERIFY(window()->isActiveWindow());
    m_window->actionFor(Command::Find)->trigger();
    QCOMPARE(window()->tab(), FindWindow::Tab::Find);
    QTest::keyClick(window()->focusWidget(), Qt::Key_H, Qt::ControlModifier);
    QCOMPARE(window()->tab(), FindWindow::Tab::Replace);
    QCOMPARE(field("findWhat")->text(), QString("two"));
    QCOMPARE(field("replaceWith")->text(), QString("three"));
}

void TestReplace::theSwapButtonAndItsMenu()
{
    open("left", "right");
    auto *swap = window()->findChild<QToolButton *>();
    QVERIFY(swap != nullptr && swap->isEnabled());
    swap->click();
    QCOMPARE(field("findWhat")->text(), QString("right"));
    QCOMPARE(field("replaceWith")->text(), QString("left"));
    const QList<QAction *> items = swap->menu()->actions();
    QCOMPARE(items.size(), 2);
    QCOMPARE(items[0]->text(), QString("Copy from Find to Replace"));
    QCOMPARE(items[1]->text(), QString("Copy from Replace to Find"));
    items[0]->trigger();
    QCOMPARE(field("replaceWith")->text(), QString("right"));
    field("replaceWith")->setText("other");
    items[1]->trigger();
    QCOMPARE(field("findWhat")->text(), QString("other"));
    QCOMPARE(window()->options().text, QString("other"));
    // Its icon follows light and dark.
    const QImage light = swap->icon().pixmap(16).toImage();
    m_appearance->setTheme(Theme::Dark);
    QCoreApplication::processEvents();
    QVERIFY(swap->icon().pixmap(16).toImage() != light);
    // Its menu lies inside the window when it fits there, and never over the button.
    swap->menu()->popup(swap->mapToGlobal(QPoint(0, swap->height())));
    const QRect place = swap->menu()->geometry();
    QVERIFY(!place.intersects(QRect(swap->mapToGlobal(QPoint()), swap->size())));
    QVERIFY(QRect(window()->mapToGlobal(QPoint()), window()->size()).contains(place));
    swap->menu()->close();
}

void TestReplace::theFirstClickShowsWhatWillBeReplaced()
{
    write("cat dog cat dog cat");
    open("cat", "mouse");
    press("Replace");
    QCOMPARE(text(), QByteArray("cat dog cat dog cat"));
    QCOMPARE(selected(), Range(0, 3));
    QCOMPARE(message(), QString());
    press("Replace");
    QCOMPARE(text(), QByteArray("mouse dog cat dog cat"));
    QCOMPARE(selected(), Range(10, 13));
    QCOMPARE(message(), QString("Replace: 1 occurrence was replaced. The next occurrence found."));
    press("Replace");
    press("Replace");
    QCOMPARE(text(), QByteArray("mouse dog mouse dog mouse"));
    QCOMPARE(message(), QString("Replace: 1 occurrence was replaced. No more occurrences were found."));
    QCOMPARE(selected(), Range(25, 25));
    press("Replace");
    QCOMPARE(message(), QString("Replace: no occurrence was found"));
    // Each has its own step for Undo.
    for (const char *before : {"mouse dog mouse dog cat", "mouse dog cat dog cat", "cat dog cat dog cat"}) {
        ask(SCI_UNDO);
        QCOMPARE(text(), QByteArray(before));
    }
    QVERIFY(ask(SCI_CANUNDO) == 0);
    QVERIFY(!tabs()->current()->isUnsaved());
    // A selection that isn't a match, and one that only holds one, are not replaced.
    select(0, 7);
    press("Replace");
    QCOMPARE(text(), QByteArray("cat dog cat dog cat"));
    QCOMPARE(selected(), Range(8, 11));
    tick("Match case", true);
    select(8, 8);
    field("findWhat")->setText("CAT");
    press("Replace");
    QCOMPARE(text(), QByteArray("cat dog cat dog cat"));
}

void TestReplace::replacingGoesAroundOrStops()
{
    write("cat dog cat");
    open("cat", "mouse");
    select(8, 11);
    press("Replace");
    QCOMPARE(text(), QByteArray("cat dog mouse"));
    QCOMPARE(selected(), Range(0, 3));
    QCOMPARE(message(), QString("Replace: Reached document end, started from top."));
    ask(SCI_UNDO);
    tick("Wrap around", false);
    select(8, 11);
    press("Replace");
    QCOMPARE(text(), QByteArray("cat dog mouse"));
    QCOMPARE(selected(), Range(13, 13));
    QCOMPARE(message(), QString("Replace: 1 occurrence was replaced. No more occurrences were found."));
}

void TestReplace::replacingBackward()
{
    write("cat dog cat dog cat");
    open("cat", "mouse");
    tick("Backward direction", true);
    select(16, 19);
    press("Replace");
    QCOMPARE(text(), QByteArray("cat dog cat dog mouse"));
    QCOMPARE(selected(), Range(8, 11));
    press("Replace");
    QCOMPARE(selected(), Range(0, 3));
    ask(SCI_UNDO);
    ask(SCI_UNDO);
    select(0, 3);
    press("Replace");
    QCOMPARE(text(), QByteArray("mouse dog cat dog cat"));
    QCOMPARE(selected(), Range(18, 21));
    QCOMPARE(message(), QString("Replace: Reached document beginning, started from bottom."));
}

void TestReplace::whatWasPutInIsNotNext()
{
    write("one cat");
    open("cat", "cats");
    select(4, 7);
    press("Replace");
    QCOMPARE(text(), QByteArray("one cats"));
    QCOMPARE(selected(), Range(8, 8));
    QCOMPARE(message(), QString("Replace: 1 occurrence was replaced. No more occurrences were found."));
}

void TestReplace::replaceAll_data()
{
    QTest::addColumn<QByteArray>("before");
    QTest::addColumn<QString>("what");
    QTest::addColumn<QString>("with");
    QTest::addColumn<bool>("isExtended");
    QTest::addColumn<bool>("isWholeWord");
    QTest::addColumn<QByteArray>("after");
    QTest::addColumn<int>("matches");
    QTest::newRow("longer") << QByteArray("a cat, a Cat and a CAT") << "cat" << "mouse" << false << false << QByteArray("a mouse, a mouse and a mouse") << 3;
    QTest::newRow("shorter") << QByteArray("catcatcat") << "cat" << "c" << false << false << QByteArray("ccc") << 3;
    QTest::newRow("removed") << QByteArray("xcatxcatx") << "cat" << "" << false << false << QByteArray("xxx") << 2;
    QTest::newRow("everything") << QByteArray("cat") << "cat" << "" << false << false << QByteArray() << 1;
    QTest::newRow("holding itself") << QByteArray("aaa") << "a" << "aa" << false << false << QByteArray("aaaaaa") << 3;
    QTest::newRow("over each other") << QByteArray("aaaaa") << "aa" << "b" << false << false << QByteArray("bba") << 2;
    QTest::newRow("another alphabet") << QByteArray("Ünder ünder €") << QString::fromUtf8("ü") << QString::fromUtf8("€") << false << false << QByteArray("€nder €nder €") << 2;
    QTest::newRow("line ends") << QByteArray("a\r\nb\r\n\r\nc") << "\\r\\n" << "\\n" << true << false << QByteArray("a\nb\n\nc") << 3;
    QTest::newRow("extended") << QByteArray("a,b,c") << "," << "\\t\\x41\\\\" << true << false << QByteArray("a\tA\\b\tA\\c") << 2;
    QTest::newRow("normal keeps a backslash") << QByteArray("a,b") << "," << "\\t" << false << false << QByteArray("a\\tb") << 1;
    QTest::newRow("whole words") << QByteArray("cat cats (cat)") << "cat" << "dog" << false << true << QByteArray("dog cats (dog)") << 2;
    // The second one is a whole word in the text as it was, also when the first becomes a letter beside it.
    QTest::newRow("whole words side by side") << QByteArray("a.a.") << "a." << "x" << false << true << QByteArray("xx") << 2;
    QTest::newRow("nothing") << QByteArray("cat") << "dog" << "x" << false << false << QByteArray("cat") << 0;
}

void TestReplace::replaceAll()
{
    QFETCH(QByteArray, before);
    QFETCH(QString, what);
    QFETCH(QString, with);
    QFETCH(bool, isExtended);
    QFETCH(bool, isWholeWord);
    QFETCH(QByteArray, after);
    QFETCH(int, matches);
    write(before);
    open(what, with);
    if (isExtended)
        button<QRadioButton>("Extended (\\n, \\r, \\t, \\0, \\x...)")->setChecked(true);
    tick("Match whole word only", isWholeWord);
    press("Count");
    QVERIFY2(message().startsWith(QString("Count: %1 match").arg(matches)), qPrintable(message()));  // the two always agree
    press("Replace All");
    QCOMPARE(text(), after);
    QCOMPARE(message(), matches == 1 ? QString("Replace All: 1 occurrence was replaced")
                                     : QString("Replace All: %1 occurrences were replaced").arg(matches));
    if (matches == 0) {
        QCOMPARE(ask(SCI_CANUNDO), 0);
        QVERIFY(!tabs()->current()->isUnsaved());
        return;
    }
    QVERIFY(tabs()->current()->isUnsaved());
    ask(SCI_UNDO);
    QCOMPARE(text(), before);
    QCOMPARE(ask(SCI_CANUNDO), 0);
    QVERIFY(!tabs()->current()->isUnsaved());
    ask(SCI_REDO);
    QCOMPARE(text(), after);
    QCOMPARE(ask(SCI_CANREDO), 0);
}

void TestReplace::whatWasPutInIsNeverSearched()
{
    write("ab");
    open("a", "ba");  // "bab": the "a" put in stands before the old "b"
    press("Replace All");
    QCOMPARE(text(), QByteArray("bab"));
    write("xyxy");
    open("xy", "x");  // "xx": no new "xy" is made and found
    press("Replace All");
    QCOMPARE(text(), QByteArray("xx"));
}

void TestReplace::replaceAllWorksWhereItShould()
{
    const QByteArray before("cat cat cat cat");
    write(before);
    open("cat", "o");
    select(5, 5);
    tick("Wrap around", false);
    press("Replace All");
    QCOMPARE(text(), QByteArray("cat cat o o"));
    ask(SCI_UNDO);
    select(8, 8);
    tick("Backward direction", true);
    press("Replace All");
    QCOMPARE(text(), QByteArray("o o cat cat"));
    ask(SCI_UNDO);
    // Found first, the match is selected: it belongs to what Count and Replace All work on.
    select(5, 5);
    tick("Backward direction", false);
    press("Find Next");
    QCOMPARE(selected(), (Range{8, 11}));
    press("Count");
    QCOMPARE(message(), QString("Count: 2 matches from caret to end-of-file"));
    press("Replace All");
    QCOMPARE(text(), QByteArray("cat cat o o"));
    ask(SCI_UNDO);
    select(8, 8);
    tick("Backward direction", true);
    press("Find Next");
    QCOMPARE(selected(), (Range{4, 7}));
    press("Count");
    QCOMPARE(message(), QString("Count: 2 matches from start-of-file to caret"));
    press("Replace All");
    QCOMPARE(text(), QByteArray("o o cat cat"));
    ask(SCI_UNDO);
    tick("Wrap around", true);
    press("Replace All");
    QCOMPARE(text(), QByteArray("o o o o"));
    ask(SCI_UNDO);
    QCOMPARE(text(), before);
}

void TestReplace::theSelectionCoversTheSameText()
{
    write("cat cat cat cat");
    open("cat", "mouse");
    select(4, 11);
    tick("In selection", true);
    press("Replace All");
    QCOMPARE(text(), QByteArray("cat mouse mouse cat"));
    QCOMPARE(selected(), Range(4, 15));
    QCOMPARE(ask(SCI_GETCURRENTPOS), 15);
    QCOMPARE(message(), QString("Replace All: 2 occurrences were replaced"));
    press("Replace All");  // again on the same text: nothing is left there
    QCOMPARE(message(), QString("Replace All: 0 occurrences were replaced"));
    ask(SCI_UNDO);
    QCOMPARE(text(), QByteArray("cat cat cat cat"));
    // The caret at the left side stays there; a match half in the selection is left alone.
    select(13, 4);
    press("Replace All");
    QCOMPARE(text(), QByteArray("cat mouse mouse cat"));
    QCOMPARE(ask(SCI_GETCURRENTPOS), 4);
    QCOMPARE(ask(SCI_GETANCHOR), 17);
    // Several selections, and a column.
    write("cat cat\ncat cat\n");
    ask(SCI_SETSELECTION, 3, 0);
    ask(SCI_ADDSELECTION, 11, 8);
    press("Replace All");
    QCOMPARE(text(), QByteArray("mouse cat\nmouse cat\n"));
    QCOMPARE(text_search::selections(area()), std::vector<Range>({{0, 5}, {10, 15}}));
    ask(SCI_UNDO);
    ask(SCI_SETRECTANGULARSELECTIONANCHOR, 4);
    ask(SCI_SETRECTANGULARSELECTIONCARET, 15);
    press("Replace All");
    QCOMPARE(text(), QByteArray("cat mouse\ncat mouse\n"));
    QCOMPARE(text_search::selections(area()), std::vector<Range>({{4, 9}, {14, 19}}));
    ask(SCI_UNDO);
    QCOMPARE(text(), QByteArray("cat cat\ncat cat\n"));
}

void TestReplace::theCaretAndTheScrollingStay()
{
    // Every replacement takes two lines instead of one: the lines above the part in view grow.
    write(QByteArray("cat and a line\nanother line\n").repeated(300));
    ask(SCI_GOTOPOS, static_cast<Scintilla::uptr_t>(ask(SCI_POSITIONFROMLINE, 205) + 4));
    ask(SCI_SETFIRSTVISIBLELINE, 200);
    const auto y = ask(SCI_POINTYFROMPOSITION, 0, ask(SCI_GETCURRENTPOS));
    QVERIFY(y > 0);
    open("cat", "mouse\\n");
    button<QRadioButton>("Extended (\\n, \\r, \\t, \\0, \\x...)")->setChecked(true);
    press("Replace All");
    const auto caret = ask(SCI_GETCURRENTPOS);
    QCOMPARE(ask(SCI_LINEFROMPOSITION, static_cast<Scintilla::uptr_t>(caret)), 205 + 103);
    QCOMPARE(ask(SCI_GETCOLUMN, static_cast<Scintilla::uptr_t>(caret)), 4);
    QCOMPARE(ask(SCI_GETFIRSTVISIBLELINE), 300);
    // Out of view it stays there.
    ask(SCI_GOTOPOS, 3);
    ask(SCI_SETFIRSTVISIBLELINE, 100);
    field("findWhat")->setText("another");
    field("replaceWith")->setText("one more");
    press("Replace All");
    QCOMPARE(ask(SCI_GETCURRENTPOS), 3);
    QCOMPARE(ask(SCI_GETFIRSTVISIBLELINE), 100);
    QCOMPARE(ask(SCI_GETXOFFSET), 0);
    // A caret inside a match comes to its start; one behind it stays behind it.
    write("one cat two");
    field("findWhat")->setText("cat");
    field("replaceWith")->setText("mouse");
    ask(SCI_GOTOPOS, 6);
    press("Replace All");
    QCOMPARE(ask(SCI_GETCURRENTPOS), 4);
    write("one cat two");
    ask(SCI_GOTOPOS, 7);
    press("Replace All");
    QCOMPARE(ask(SCI_GETCURRENTPOS), 9);
}

void TestReplace::undoIsOneStepApartFromTyping()
{
    write("cat cat");
    area()->setFocus();
    ask(SCI_GOTOPOS, 7);
    QTest::keyClicks(area(), "cat");
    open("cat", "dog");
    press("Replace All");
    QCOMPARE(text(), QByteArray("dog dogdog"));
    ask(SCI_GOTOPOS, 10);
    ask(SCI_ADDTEXT, 1, reinterpret_cast<Scintilla::sptr_t>("!"));
    ask(SCI_UNDO);
    QCOMPARE(text(), QByteArray("dog dogdog"));
    ask(SCI_UNDO);
    QCOMPARE(text(), QByteArray("cat catcat"));
    ask(SCI_UNDO);
    QCOMPARE(text(), QByteArray("cat cat"));
}

void TestReplace::everyTabHasItsOwnUndo()
{
    write("new cat");
    const QByteArray a("cat\r\ncat\r\n\xE2\x82\xAC cat");
    const QByteArray b("no match");
    openFile("a.txt", a);
    openFile("b.txt", b);
    const std::vector<Document *> all = tabs()->documents();
    open("cat", "mouse");
    select(0, 2);
    tick("In selection", true);  // for these the whole of every tab counts
    std::vector<Question> asked;
    m_window->finder()->setAsker([&asked](QWidget *, const Question &question) {
        asked.push_back(question);
        return Answer::Yes;
    });
    press("Replace All in All Opened Documents");
    QCOMPARE(asked.size(), std::size_t(1));
    QCOMPARE(asked[0].title, QString("Are you sure?"));
    QCOMPARE(asked[0].text, QString("Are you sure you want to replace all occurrences in all open documents?"));
    QCOMPARE(message(), QString("Replace in Opened Files: 4 occurrences were replaced"));
    QCOMPARE(tabs()->current(), all[2]);
    QCOMPARE(all[0]->bytes(), QByteArray("new mouse"));
    QCOMPARE(all[1]->bytes(), QByteArray("mouse\r\nmouse\r\n\xE2\x82\xAC mouse"));
    QCOMPARE(all[2]->bytes(), b);
    QVERIFY(all[1]->isUnsaved() && !all[2]->isUnsaved());
    all[1]->textArea()->send(SCI_UNDO);
    QCOMPARE(all[1]->bytes(), a);
    QVERIFY(!all[1]->isUnsaved());
    QCOMPARE(all[0]->bytes(), QByteArray("new mouse"));  // the other one has its own
    all[0]->textArea()->send(SCI_UNDO);
    QCOMPARE(all[0]->bytes(), QByteArray("new cat"));
    QCOMPARE(all[0]->textArea()->send(SCI_CANUNDO) + all[1]->textArea()->send(SCI_CANUNDO) + all[2]->textArea()->send(SCI_CANUNDO), 0);
}

void TestReplace::aTabThatWasNotShownKeepsItsPlace()
{
    write(QByteArray("cat and a line\nanother line\n").repeated(300));
    ask(SCI_SETSEL, static_cast<Scintilla::uptr_t>(ask(SCI_POSITIONFROMLINE, 205) + 2), ask(SCI_POSITIONFROMLINE, 205) + 6);
    ask(SCI_SETFIRSTVISIBLELINE, 201);
    tabs()->current()->markUnsaved();
    openFile("a.txt", "cat");
    m_window->close();
    startProgram();
    const Document *hidden = tabs()->documents()[0];
    QVERIFY(tabs()->current() != hidden);
    open("cat", "mouse\\n");
    button<QRadioButton>("Extended (\\n, \\r, \\t, \\0, \\x...)")->setChecked(true);
    press("Replace All in All Opened Documents");
    QCOMPARE(message(), QString("Replace in Opened Files: 301 occurrences were replaced"));
    tabs()->setCurrent(tabs()->documents()[0]);
    QCoreApplication::processEvents();
    QCOMPARE(ask(SCI_GETFIRSTVISIBLELINE), 201 + 101);
    const auto line = ask(SCI_POSITIONFROMLINE, 205 + 103);
    QCOMPARE(selected(), Range(line + 2, line + 6));
}

void TestReplace::theQuestionCanBeRefused()
{
    write("cat");
    open("cat", "dog");
    for (const Answer answer : {Answer::No, Answer::Cancel}) {
        m_window->finder()->setAsker([answer](QWidget *, const Question &) { return answer; });
        press("Replace All in All Opened Documents");
        QCOMPARE(text(), QByteArray("cat"));
        QCOMPARE(ask(SCI_CANUNDO), 0);
    }
}

void TestReplace::anEncodingThatCantHoldItRefuses()
{
    QVERIFY(encodings::canHold("caf\xC3\xA9 \xE2\x82\xAC?", "ANSI"));
    QVERIFY(!encodings::canHold("\xD0\x96", "ANSI"));
    QVERIFY(encodings::canHold("\xD0\x96", "Windows-1251"));
    QVERIFY(encodings::canHold("\xF0\x9F\x98\x80", "UTF-16 LE BOM"));
    Document *unicode = openFile("u.txt", "cat \xD0\x96");
    Document *ansi = openFile("a.txt", "cat caf\xE9");
    ansi->setEncoding("ANSI");
    const QByteArray before = ansi->bytes();
    open("cat", QString::fromUtf8("\xD0\x96"));
    select(0, 3);
    for (const char *name : {"Replace", "Replace All"}) {
        press(name);
        QCOMPARE(ansi->bytes(), before);
        QCOMPARE(message(), QString("Replace: can't replace with non-ANSI text in ANSI document"));
    }
    press("Replace All in All Opened Documents");
    QCOMPARE(ansi->bytes(), before);
    QCOMPARE(unicode->bytes(), QByteArray("\xD0\x96 \xD0\x96"));
    QCOMPARE(message(), QString("Replace in Opened Files: 1 occurrence was replaced"));
    QVERIFY2(window()->result()->toolTip().contains("a.txt"), qPrintable(window()->result()->toolTip()));
    field("replaceWith")->setText(QString::fromUtf8("\xC3\xA9"));
    press("Replace All");
    QCOMPARE(ansi->bytes(), QByteArray("\xC3\xA9 caf\xC3\xA9"));
}

void TestReplace::aReadOnlyTextStays()
{
    Document *locked = openFile("locked.txt", "cat");
    Document *other = openFile("other.txt", "cat");
    open("cat", "dog");
    QVERIFY(button<QPushButton>("Replace")->isEnabled());
    locked->setReadOnly(true);
    tabs()->setCurrent(locked);
    QVERIFY(!button<QPushButton>("Replace")->isEnabled());
    QVERIFY(!button<QPushButton>("Replace All")->isEnabled());
    QVERIFY(button<QPushButton>("Replace All in All Opened Documents")->isEnabled());
    press("Replace All in All Opened Documents");
    QCOMPARE(locked->bytes(), QByteArray("cat"));
    QCOMPARE(other->bytes(), QByteArray("dog"));
    QVERIFY(window()->result()->toolTip().contains("locked.txt"));
    tabs()->setCurrent(other);
    QVERIFY(button<QPushButton>("Replace")->isEnabled());
    other->setReadOnly(true);  // while the window is open
    QVERIFY(!button<QPushButton>("Replace All")->isEnabled());
    other->setReadOnly(false);
    // A file that can't be written: only saving it fails.
    QFile::setPermissions(other->path(), QFile::ReadOwner);
    field("findWhat")->setText("dog");
    press("Replace All");
    QCOMPARE(other->bytes(), QByteArray("cat").replace("cat", field("replaceWith")->text().toUtf8()));
}

void TestReplace::aTextThatWouldBeTooLargeStays()
{
    const QByteArray before = QByteArray("a").repeated(70'000);
    write(before);
    open("a", QString("b").repeated(32'767));  // the most the field takes
    press("Replace All");
    QCOMPARE(text(), before);
    QCOMPARE(ask(SCI_CANUNDO), 0);
    QCOMPARE(message(), QString("Replace All: the text would become larger than 2 GB. Nothing was replaced."));
    field("findWhat")->setText(QString("a").repeated(100));  // it fits after all: the matches are counted
    press("Replace All");
    QCOMPARE(message(), QString("Replace All: 700 occurrences were replaced"));
    ask(SCI_UNDO);
    QCOMPARE(text(), before);
}

void TestReplace::withoutATextNothingHappens()
{
    write("cat");
    open("", "dog");
    for (const char *name : {"Replace", "Replace All", "Replace All in All Opened Documents"}) {
        press(name);
        QCOMPARE(text(), QByteArray("cat"));
        QCOMPARE(message(), QString());
    }
}

void TestReplace::bothTextsAreKeptForTheNextStart()
{
    write("cat");
    open("cat", "dog");
    press("Replace All");
    field("replaceWith")->setText("bird");
    press("Replace All");
    window()->reject();
    startProgram();
    m_window->actionFor(Command::Replace)->trigger();
    QCOMPARE(field("replaceWith")->text(), QString("bird"));
    QCOMPARE(field("replaceWith")->history(), QStringList({"bird", "dog"}));
    QCOMPARE(field("findWhat")->history(), QStringList({"cat"}));
}

void TestReplace::manyMatchesStayUsable()
{
    const QByteArray before = QByteArray("a cat and a line of text\n").repeated(100'000);
    write(before);
    open("cat", "mouse");
    QElapsedTimer clock;
    clock.start();
    press("Replace All");
    QVERIFY2(clock.elapsed() < 5000, qPrintable(QString::number(clock.elapsed())));
    QCOMPARE(message(), QString("Replace All: " + QLocale().toString(100000) + " occurrences were replaced"));
    QCOMPARE(text(), QByteArray("a mouse and a line of text\n").repeated(100'000));
    clock.restart();
    ask(SCI_UNDO);
    QVERIFY2(clock.elapsed() < 5000, qPrintable(QString::number(clock.elapsed())));
    QCOMPARE(text(), before);
}

QTEST_MAIN(TestReplace)
#include "test_replace.moc"
