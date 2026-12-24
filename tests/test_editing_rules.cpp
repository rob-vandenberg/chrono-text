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

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/text_editing.h"
#include "main_window.h"
#include "menu_table.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QContextMenuEvent>
#include <QFontDatabase>
#include <QMenu>
#include <QTimer>
#include <QtTest>

#include <functional>
#include <memory>

// --- Version ------------------------------------------------------------
// test_editing_rules.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: The font of the text is there on every system
// v1.2.162: Comment: the window is called Preferences
// v0.1.43: Initial release

using namespace chrono_text;

// What the rules of Preferences › Editing do in the text area.
class TestEditingRules : public QObject
{
    Q_OBJECT

private slots:
    // Columns need a font whose characters are all as wide.
    void initTestCase() { QCOMPARE_GE(QFontDatabase::addApplicationFont(":/fonts/cascadia/CascadiaMono-Regular.ttf"), 0); }
    void init();
    void cleanup();

    void theDefaults();
    void ctrlClickAddsACaretOnlyWhenItMay();
    void aColumnBecomesCaretsOnlyWhenItMay_data();
    void aColumnBecomesCaretsOnlyWhenItMay();
    void theCaretGoesPastTheEndOfALine();
    void theTextScrollsPastItsLastLine();
    void copyAndCutTakeTheWholeLine();
    void withoutItCopyAndCutNeedASelection();
    void aRightClickKeepsTheSelection();
    void selectedTextIsDraggedOnlyWhenItMay();
    void extraCharactersBelongToAWord();
    void theIndentOfTheTabsLanguage();
    void backspaceRemovesAWholeIndent();
    void aChangeLeavesTheTextAlone();
    void columnEditingWorksWithEveryCombination();

private:
    ScintillaEditBase *area() const { return m_window->documentTabs()->current()->textArea(); }
    TextEditing *editing() const { return m_window->textEditing(); }
    Scintilla::sptr_t ask(unsigned int message, Scintilla::uptr_t number = 0, Scintilla::sptr_t value = 0) const { return area()->send(message, number, value); }
    void setText(const char *text) { ask(SCI_SETTEXT, 0, reinterpret_cast<Scintilla::sptr_t>(text)); ask(SCI_EMPTYUNDOBUFFER); }
    QByteArray text() const
    {
        QByteArray buffer(static_cast<qsizetype>(ask(SCI_GETLENGTH)) + 1, '\0');
        ask(SCI_GETTEXT, static_cast<Scintilla::uptr_t>(buffer.size()), reinterpret_cast<Scintilla::sptr_t>(buffer.data()));
        buffer.chop(1);
        return buffer;
    }
    QPoint pointOf(Scintilla::sptr_t position) const
    {
        return QPoint(static_cast<int>(ask(SCI_POINTXFROMPOSITION, 0, position)) + 1,
                      static_cast<int>(ask(SCI_POINTYFROMPOSITION, 0, position) + ask(SCI_TEXTHEIGHT, 0) / 2));
    }
    void click(Scintilla::sptr_t position, Qt::KeyboardModifiers keys = Qt::NoModifier)
    {
        QTest::mouseClick(area()->viewport(), Qt::LeftButton, keys, pointOf(position));
        QTest::qWait(1);
    }
    void rightClick(Scintilla::sptr_t position);
    void selectColumn(Scintilla::sptr_t anchor, Scintilla::sptr_t caret)
    {
        ask(SCI_SETRECTANGULARSELECTIONANCHOR, static_cast<Scintilla::uptr_t>(anchor));
        ask(SCI_SETRECTANGULARSELECTIONCARET, static_cast<Scintilla::uptr_t>(caret));
    }
    void change(const std::function<void(TypingRules &)> &how)
    {
        TypingRules rules = editing()->typing();
        how(rules);
        editing()->setTyping(rules);
    }
    void run(Command command) { m_window->actionFor(command)->trigger(); }

    std::unique_ptr<MainWindow> m_window;
};

void TestEditingRules::init()
{
    m_window = std::make_unique<MainWindow>();
    m_window->resize(700, 500);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
    area()->setFocus();
}

void TestEditingRules::cleanup()
{
    m_window.reset();
}

void TestEditingRules::theDefaults()
{
    QCOMPARE(ask(SCI_GETTABWIDTH), 4);
    QCOMPARE(ask(SCI_GETUSETABS), 1);
    QCOMPARE(ask(SCI_GETBACKSPACEUNINDENTS), 0);
    QCOMPARE(ask(SCI_GETENDATLASTLINE), 0);
    QCOMPARE(ask(SCI_GETDRAGDROPENABLED), 1);
    QCOMPARE(ask(SCI_GETVIRTUALSPACEOPTIONS), SCVS_RECTANGULARSELECTION);
    QCOMPARE(ask(SCI_GETMULTIPLESELECTION), 1);
}

void TestEditingRules::ctrlClickAddsACaretOnlyWhenItMay()
{
    setText("first line\nsecond line\nthird line");
    click(2);
    click(14, Qt::ControlModifier);
    QCOMPARE(ask(SCI_GETSELECTIONS), 2);
    change([](TypingRules &rules) { rules.ctrlClickAddsCaret = false; });
    QCOMPARE(ask(SCI_GETSELECTIONS), 2);  // the carets there are stay
    QTest::qWait(QApplication::doubleClickInterval() + 10);
    click(4, Qt::ControlModifier);
    QCOMPARE(ask(SCI_GETSELECTIONS), 1);
    QCOMPARE(ask(SCI_GETCURRENTPOS), 4);
    QCOMPARE(ask(SCI_GETMULTIPLESELECTION), 1);
    QTest::keyClicks(area(), "x");
    QCOMPARE(text(), QByteArray("firsxt line\nsecond line\nthird line"));
}

void TestEditingRules::aColumnBecomesCaretsOnlyWhenItMay_data()
{
    QTest::addColumn<int>("key");
    QTest::newRow("left") << int(Qt::Key_Left);
    QTest::newRow("right") << int(Qt::Key_Right);
    QTest::newRow("up") << int(Qt::Key_Up);
    QTest::newRow("down") << int(Qt::Key_Down);
    QTest::newRow("home") << int(Qt::Key_Home);
    QTest::newRow("end") << int(Qt::Key_End);
}

void TestEditingRules::aColumnBecomesCaretsOnlyWhenItMay()
{
    QFETCH(int, key);
    setText("abcd\nabcd\nabcd\nabcd");
    selectColumn(1, 13);
    QTest::keyClick(area(), static_cast<Qt::Key>(key));
    QCOMPARE(ask(SCI_GETSELECTIONS), 3);
    change([](TypingRules &rules) { rules.columnBecomesCarets = false; });
    selectColumn(1, 13);
    QTest::keyClick(area(), static_cast<Qt::Key>(key));
    QCOMPARE(ask(SCI_GETSELECTIONS), 1);
    QCOMPARE(ask(SCI_GETSELECTIONEMPTY), 1);
}

void TestEditingRules::theCaretGoesPastTheEndOfALine()
{
    setText("ab\nabcdef");
    ask(SCI_GOTOPOS, 2);
    QTest::keyClick(area(), Qt::Key_Right);
    QCOMPARE(ask(SCI_GETCURRENTPOS), 3);  // the next line
    change([](TypingRules &rules) { rules.caretGoesPastLineEnd = true; });
    ask(SCI_GOTOPOS, 2);
    for (int step = 0; step < 3; ++step)
        QTest::keyClick(area(), Qt::Key_Right);
    QCOMPARE(ask(SCI_GETCURRENTPOS), 2);
    QCOMPARE(text(), QByteArray("ab\nabcdef"));  // nothing is typed yet
    QTest::keyClicks(area(), "x");
    QCOMPARE(text(), QByteArray("ab   x\nabcdef"));
}

void TestEditingRules::theTextScrollsPastItsLastLine()
{
    setText(QByteArray(100, '\n').constData());
    ask(SCI_SETFIRSTVISIBLELINE, 1000);
    QCOMPARE(ask(SCI_GETFIRSTVISIBLELINE), 100);
    change([](TypingRules &rules) { rules.scrollsPastLastLine = false; });
    ask(SCI_SETFIRSTVISIBLELINE, 1000);
    QVERIFY(ask(SCI_GETFIRSTVISIBLELINE) < 100);
    QVERIFY(ask(SCI_GETFIRSTVISIBLELINE) + ask(SCI_LINESONSCREEN) >= 100);
}

void TestEditingRules::copyAndCutTakeTheWholeLine()
{
    setText("one\ntwo\nthree");
    ask(SCI_GOTOPOS, 5);
    run(Command::Copy);
    QCOMPARE(QApplication::clipboard()->text(), QString("two\n"));
    QCOMPARE(text(), QByteArray("one\ntwo\nthree"));
    run(Command::Paste);  // a line of its own, wherever the caret is
    QCOMPARE(text(), QByteArray("one\ntwo\ntwo\nthree"));
    QCOMPARE(ask(SCI_GETCURRENTPOS), 9);  // still in its own line
    run(Command::Undo);
    QCOMPARE(text(), QByteArray("one\ntwo\nthree"));
    ask(SCI_SETEOLMODE, SC_EOL_CRLF);  // the line ending of the tab it goes to
    ask(SCI_GOTOPOS, 4);
    run(Command::Paste);
    QCOMPARE(text(), QByteArray("one\ntwo\r\ntwo\nthree"));
    QCOMPARE(ask(SCI_GETCURRENTPOS), 9);
    ask(SCI_SETEOLMODE, SC_EOL_LF);
    setText("one\ntwo\ntwo\nthree");
    ask(SCI_GOTOPOS, 1);
    run(Command::Cut);
    QCOMPARE(QApplication::clipboard()->text(), QString("one\n"));
    QCOMPARE(text(), QByteArray("two\ntwo\nthree"));
    run(Command::Undo);
    QCOMPARE(text(), QByteArray("one\ntwo\ntwo\nthree"));
    ask(SCI_SETSEL, 0, 2);  // a selection is copied as it is
    run(Command::Copy);
    QCOMPARE(QApplication::clipboard()->text(), QString("on"));
}

void TestEditingRules::withoutItCopyAndCutNeedASelection()
{
    change([](TypingRules &rules) { rules.copiesWholeLine = false; });
    setText("one\ntwo");
    QApplication::clipboard()->setText("before");
    run(Command::Copy);
    run(Command::Cut);
    QCOMPARE(QApplication::clipboard()->text(), QString("before"));
    QCOMPARE(text(), QByteArray("one\ntwo"));
}

void TestEditingRules::rightClick(Scintilla::sptr_t position)
{
    bool isOpened = false;
    QTimer::singleShot(0, this, [&isOpened] {
        if (QWidget *menu = QApplication::activePopupWidget()) {
            isOpened = true;
            menu->close();
        }
    });
    const QPoint place = pointOf(position);
    QContextMenuEvent event(QContextMenuEvent::Mouse, place, area()->viewport()->mapToGlobal(place));
    QCoreApplication::sendEvent(area()->viewport(), &event);
    QCoreApplication::processEvents();
    QVERIFY(isOpened);
}

void TestEditingRules::aRightClickKeepsTheSelection()
{
    setText("one two three\nfour five six\nseven");
    ask(SCI_SETSEL, 4, 7);
    rightClick(20);
    QCOMPARE(ask(SCI_GETSELECTIONEMPTY), 1);
    QCOMPARE(ask(SCI_GETCURRENTPOS), 20);
    change([](TypingRules &rules) { rules.keepsSelectionOnRightClick = true; });
    ask(SCI_SETSEL, 4, 7);
    rightClick(20);
    QCOMPARE(ask(SCI_GETSELECTIONSTART), 4);
    QCOMPARE(ask(SCI_GETSELECTIONEND), 7);
    selectColumn(1, 16);
    rightClick(30);
    QCOMPARE(ask(SCI_SELECTIONISRECTANGLE), 1);
    ask(SCI_SETEMPTYSELECTION, 0);  // without a selection the caret goes along
    rightClick(20);
    QCOMPARE(ask(SCI_GETCURRENTPOS), 20);
}

void TestEditingRules::selectedTextIsDraggedOnlyWhenItMay()
{
    setText("one two three");
    ask(SCI_SETSEL, 0, 7);
    change([](TypingRules &rules) { rules.dragsSelection = false; });
    // A press inside the selection starts a new one.
    QTest::mousePress(area()->viewport(), Qt::LeftButton, Qt::NoModifier, pointOf(2));
    QCOMPARE(ask(SCI_GETSELECTIONEMPTY), 1);
    QTest::mouseRelease(area()->viewport(), Qt::LeftButton, Qt::NoModifier, pointOf(2));
    change([](TypingRules &rules) { rules.dragsSelection = true; });
    QTest::qWait(QApplication::doubleClickInterval() + 10);
    ask(SCI_SETSEL, 0, 7);
    QTest::mousePress(area()->viewport(), Qt::LeftButton, Qt::NoModifier, pointOf(2));
    QCOMPARE(ask(SCI_GETSELECTIONEMPTY), 0);
    QTest::mouseRelease(area()->viewport(), Qt::LeftButton, Qt::NoModifier, pointOf(2));
}

void TestEditingRules::extraCharactersBelongToAWord()
{
    setText("a my-own-word b");
    const auto endOfWord = [this] { return ask(SCI_WORDENDPOSITION, 2, 1); };
    QCOMPARE(endOfWord(), 4);
    change([](TypingRules &rules) { rules.extraWordCharacters = "-"; });
    QCOMPARE(endOfWord(), 13);
    run(Command::New);  // a new tab too
    setText("a my-own-word b");
    QCOMPARE(endOfWord(), 13);
    change([](TypingRules &rules) { rules.extraWordCharacters.clear(); });
    QCOMPARE(endOfWord(), 4);
}

void TestEditingRules::theIndentOfTheTabsLanguage()
{
    Document *document = m_window->documentTabs()->current();
    for (const char *language : {"python", "yaml"}) {
        document->setLanguage(language);
        QCOMPARE(ask(SCI_GETUSETABS), 0);
        QCOMPARE(ask(SCI_GETTABWIDTH), 4);
    }
    Indentation indentation = editing()->indentation();
    indentation.general = {true, 2, true};
    indentation.own["cpp"] = {false, 8, false};
    indentation.own.erase("yaml");
    editing()->setIndentation(indentation);
    QCOMPARE(ask(SCI_GETTABWIDTH), 2);  // YAML uses the general values now
    document->setLanguage("python");
    QCOMPARE(ask(SCI_GETTABWIDTH), 4);
    document->setLanguage("cpp");
    QCOMPARE(ask(SCI_GETTABWIDTH), 8);
    QCOMPARE(ask(SCI_GETUSETABS), 1);
    QCOMPARE(ask(SCI_GETBACKSPACEUNINDENTS), 0);
    document->setLanguage("normal");
    QCOMPARE(ask(SCI_GETTABWIDTH), 2);
    QCOMPARE(ask(SCI_GETUSETABS), 0);
    QCOMPARE(ask(SCI_GETBACKSPACEUNINDENTS), 1);
    QTest::keyClick(area(), Qt::Key_Tab);
    QCOMPARE(text(), QByteArray("  "));
}

void TestEditingRules::backspaceRemovesAWholeIndent()
{
    Indentation indentation = editing()->indentation();
    indentation.general = {true, 4, false};
    editing()->setIndentation(indentation);
    setText("        word");
    ask(SCI_GOTOPOS, 8);
    QTest::keyClick(area(), Qt::Key_Backspace);
    QCOMPARE(text(), QByteArray("       word"));
    QTest::keyClicks(area(), " ");
    indentation.general.backspaceRemovesIt = true;
    editing()->setIndentation(indentation);
    QTest::keyClick(area(), Qt::Key_Backspace);
    QCOMPARE(text(), QByteArray("    word"));
}

void TestEditingRules::aChangeLeavesTheTextAlone()
{
    setText("\tone\n        two\n\tthree");
    const QByteArray before = text();
    Indentation indentation = editing()->indentation();
    indentation.general = {true, 8, true};
    editing()->setIndentation(indentation);
    change([](TypingRules &rules) { rules = {false, false, true, false, false, true, false, "-."}; });
    QCOMPARE(text(), before);
    QCOMPARE(ask(SCI_GETMODIFY), 0);
    QCOMPARE(ask(SCI_GETCOLUMN, 1), 8);  // the tab is shown wider
}

void TestEditingRules::columnEditingWorksWithEveryCombination()
{
    for (int combination = 0; combination < 64; ++combination) {
        const auto isOn = [combination](int bit) { return (combination >> bit & 1) != 0; };
        change([&isOn](TypingRules &rules) {
            rules = {isOn(0), isOn(1), isOn(2), isOn(3), isOn(4), isOn(5), true, {}};
        });
        Indentation indentation = editing()->indentation();
        indentation.general = {isOn(3), 4, isOn(4)};
        editing()->setIndentation(indentation);
        const QByteArray which = QByteArray::number(combination);
        // Typing on every row, the short one filled up with spaces.
        setText("abcdef\nab\nabcdef");
        ask(SCI_SETRECTANGULARSELECTIONANCHOR, 4);
        ask(SCI_SETRECTANGULARSELECTIONCARET, 14);
        QCOMPARE(ask(SCI_GETSELECTIONS), 3);
        QTest::keyClicks(area(), "x");
        QVERIFY2(text() == "abcdxef\nab  x\nabcdxef", which + ": " + text());
        QTest::keyClick(area(), Qt::Key_Backspace);
        QVERIFY2(text() == "abcdef\nab  \nabcdef", which + ": " + text());
        // Copying and deleting a column.
        setText("abcdef\nabcdef");
        selectColumn(1, 10);
        run(Command::Copy);
        QCOMPARE(QApplication::clipboard()->text(), QString("bc\nbc\n"));
        run(Command::Delete);
        QVERIFY2(text() == "adef\nadef", which + ": " + text());
        // Pasting it back as a column.
        ask(SCI_GOTOPOS, 1);
        run(Command::Paste);
        QVERIFY2(text() == "abcdef\nabcdef", which + ": " + text());
        // Escape leaves one caret.
        selectColumn(1, 10);
        QTest::keyClick(area(), Qt::Key_Escape);
        QCOMPARE(ask(SCI_GETSELECTIONS), 1);
    }
}

QTEST_MAIN(TestEditingRules)
#include "test_editing_rules.moc"
