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

#include "chrono/dialog/c_window_blocker.h"
#include "chrono/dialog/c_dialog_box.h"
#include "dialog_boxes.h"
#include "documents/column_mode_tip.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "main_window.h"
#include "menu_table.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QFontDatabase>
#include <QTimer>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_column_editing.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: The font of the text is there on every system
// v1.2.156: The boxes are a CDialogBox
// v1.0.133: Uses the Chrono C++ library
// v0.0.25: Begin/End Select, in Column Mode, and the Column Mode Tip
// v0.0.24: Initial release

using namespace chrono_text;

class TestColumnEditing : public QObject
{
    Q_OBJECT

private slots:
    // Columns need a font whose characters are all as wide.
    void initTestCase() { QCOMPARE_GE(QFontDatabase::addApplicationFont(":/fonts/cascadia/CascadiaMono-Regular.ttf"), 0); }
    void init();
    void cleanup();

    void altDragSelectsAColumn();
    void altPressedDuringADragSwitchesToAColumn();
    void altShiftKeysReachPastShortLines();
    void typingInsertsOnEveryRowAndFillsShortRows();
    void typingReplacesTheSelectedPartOfEveryRow();
    void backspaceAndDeleteWorkOnEveryRow();
    void aCopiedColumnIsPastedAsAColumn();
    void aCutColumnIsPastedAsABlockAtOneCaret();
    void aColumnTurnsIntoCaretsOnTheKeys_data();
    void aColumnTurnsIntoCaretsOnTheKeys();
    void escapeLeavesOneCaret();
    void ctrlClickAddsCaretsThatAllType();
    void deleteAtLineEndsRemovesTheWholeLineEnding();
    void pasteGivesEachCaretItsLine();
    void pasteIntoAColumnFillsShortRows();
    void outsideAColumnTheCaretStaysInTheText();
    void beginEndSelectSelectsFromTheStartToTheCaret();
    void beginEndSelectInColumnModeSelectsAColumn();
    void theStartedItemIsCheckedAndTheOtherGreyed();
    void eachTabKeepsItsOwnStart();
    void columnModeShowsTheTip();

private:
    ScintillaEditBase *area() const { return m_window->documentTabs()->current()->textArea(); }
    void setText(const char *text) { area()->send(SCI_SETTEXT, 0, reinterpret_cast<Scintilla::sptr_t>(text)); area()->send(SCI_EMPTYUNDOBUFFER); }
    QByteArray text() const
    {
        const auto length = area()->send(SCI_GETLENGTH);
        QByteArray buffer(static_cast<qsizetype>(length) + 1, Qt::Uninitialized);
        area()->send(SCI_GETTEXT, static_cast<Scintilla::uptr_t>(length + 1), reinterpret_cast<Scintilla::sptr_t>(buffer.data()));
        buffer.truncate(static_cast<qsizetype>(length));
        return buffer;
    }
    Scintilla::sptr_t at(int line, int column) const { return area()->send(SCI_FINDCOLUMN, static_cast<Scintilla::uptr_t>(line), column); }
    QPoint pointAt(int line, int column) const
    {
        const auto position = at(line, column);
        const auto height = area()->send(SCI_TEXTHEIGHT, 0);
        return QPoint(static_cast<int>(area()->send(SCI_POINTXFROMPOSITION, 0, position)),
                      static_cast<int>(area()->send(SCI_POINTYFROMPOSITION, 0, position) + height / 2));
    }
    // A column from (line, column) to (lastLine, lastColumn); a column past a line's end lies in virtual space.
    void selectColumn(int line, int column, int lastLine, int lastColumn)
    {
        area()->send(SCI_SETRECTANGULARSELECTIONANCHOR, at(line, column));
        area()->send(SCI_SETRECTANGULARSELECTIONCARET, at(lastLine, lastColumn));
        const auto lastEnd = area()->send(SCI_GETLINEENDPOSITION, static_cast<Scintilla::uptr_t>(lastLine));
        if (at(lastLine, lastColumn) == lastEnd)
            area()->send(SCI_SETRECTANGULARSELECTIONCARETVIRTUALSPACE,
                         lastColumn - area()->send(SCI_GETCOLUMN, static_cast<Scintilla::uptr_t>(lastEnd)));
    }
    QByteArray selectionText(int index) const
    {
        const auto n = static_cast<Scintilla::uptr_t>(index);
        const auto start = area()->send(SCI_GETSELECTIONNSTART, n);
        const auto end = area()->send(SCI_GETSELECTIONNEND, n);
        return text().mid(static_cast<qsizetype>(start), static_cast<qsizetype>(end - start));
    }
    void run(Command command) { m_window->actionFor(command)->trigger(); }

    std::unique_ptr<MainWindow> m_window;
};

void TestColumnEditing::init()
{
    m_window = std::make_unique<MainWindow>();
    m_window->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
    area()->setFocus();
}

void TestColumnEditing::cleanup()
{
    m_window.reset();
}

void TestColumnEditing::altDragSelectsAColumn()
{
    setText("abcdef\nabcdef\nabcdef\n");
    QWidget *viewport = area()->viewport();
    QTest::mousePress(viewport, Qt::LeftButton, Qt::AltModifier, pointAt(0, 1));
    QTest::mouseMove(viewport, pointAt(2, 3));
    QTest::mouseRelease(viewport, Qt::LeftButton, Qt::AltModifier, pointAt(2, 3));
    QVERIFY(area()->send(SCI_SELECTIONISRECTANGLE) != 0);
    QCOMPARE(area()->send(SCI_GETSELECTIONS), 3);
    for (int row = 0; row < 3; ++row)
        QCOMPARE(selectionText(row), QByteArray("bc"));
}

void TestColumnEditing::altPressedDuringADragSwitchesToAColumn()
{
    setText("abcdef\nabcdef\nabcdef\n");
    QWidget *viewport = area()->viewport();
    QTest::mousePress(viewport, Qt::LeftButton, Qt::NoModifier, pointAt(0, 1));
    QMouseEvent move(QEvent::MouseMove, pointAt(2, 3), viewport->mapToGlobal(pointAt(2, 3)), Qt::NoButton, Qt::LeftButton,
                     Qt::AltModifier);
    QTest::keyPress(area(), Qt::Key_Alt, Qt::AltModifier);
    QApplication::sendEvent(viewport, &move);
    QTest::mouseRelease(viewport, Qt::LeftButton, Qt::AltModifier, pointAt(2, 3));
    QTest::keyRelease(area(), Qt::Key_Alt);
    QVERIFY(area()->send(SCI_SELECTIONISRECTANGLE) != 0);
    QCOMPARE(area()->send(SCI_GETSELECTIONS), 3);
}

void TestColumnEditing::altShiftKeysReachPastShortLines()
{
    setText("abcdef\nab\nabcdef\n");
    area()->send(SCI_GOTOPOS, at(0, 4));
    area()->send(SCI_CHOOSECARETX);  // as a click or typing would
    QTest::keyClick(area(), Qt::Key_Down, Qt::AltModifier | Qt::ShiftModifier);
    QTest::keyClick(area(), Qt::Key_Down, Qt::AltModifier | Qt::ShiftModifier);
    QVERIFY(area()->send(SCI_SELECTIONISRECTANGLE) != 0);
    QCOMPARE(area()->send(SCI_GETSELECTIONS), 3);
    // The short row's part lies past its end: two columns of virtual space, no characters.
    QCOMPARE(area()->send(SCI_GETSELECTIONNCARET, 1), at(1, 2));
    QCOMPARE(area()->send(SCI_GETSELECTIONNCARETVIRTUALSPACE, 1), 2);
    QCOMPARE(selectionText(1), QByteArray());
}

void TestColumnEditing::typingInsertsOnEveryRowAndFillsShortRows()
{
    setText("abcdef\nab\nabcdef\n");
    selectColumn(0, 4, 2, 4);
    QTest::keyClicks(area(), "X");
    QCOMPARE(text(), QByteArray("abcdXef\nab  X\nabcdXef\n"));
    area()->send(SCI_UNDO);
    QCOMPARE(text(), QByteArray("abcdef\nab\nabcdef\n"));  // the key on all rows is undone at once
}

void TestColumnEditing::typingReplacesTheSelectedPartOfEveryRow()
{
    setText("abcdef\nabcdef\nabcdef\n");
    selectColumn(0, 1, 2, 3);
    QTest::keyClicks(area(), "Z");
    QCOMPARE(text(), QByteArray("aZdef\naZdef\naZdef\n"));
}

void TestColumnEditing::backspaceAndDeleteWorkOnEveryRow()
{
    setText("abcdef\nabcdef\nabcdef\n");
    selectColumn(0, 2, 2, 2);
    QTest::keyClick(area(), Qt::Key_Backspace);
    QCOMPARE(text(), QByteArray("acdef\nacdef\nacdef\n"));
    QTest::keyClick(area(), Qt::Key_Delete);
    QCOMPARE(text(), QByteArray("adef\nadef\nadef\n"));
}

void TestColumnEditing::aCopiedColumnIsPastedAsAColumn()
{
    setText("abcdef\nabcdef\nabcdef\n");
    selectColumn(0, 1, 2, 3);
    run(Command::Copy);
    selectColumn(0, 5, 2, 5);
    run(Command::Paste);
    QCOMPARE(text(), QByteArray("abcdebcf\nabcdebcf\nabcdebcf\n"));
}

void TestColumnEditing::aCutColumnIsPastedAsABlockAtOneCaret()
{
    setText("abcdef\nabcdef\nabcdef\nxyz\n");
    selectColumn(0, 1, 2, 3);
    run(Command::Cut);
    QCOMPARE(text(), QByteArray("adef\nadef\nadef\nxyz\n"));
    area()->send(SCI_GOTOPOS, at(1, 0));
    run(Command::Paste);
    // Each line of the column under the previous one, at the same column.
    QCOMPARE(text(), QByteArray("adef\nbcadef\nbcadef\nbcxyz\n"));
}

void TestColumnEditing::aColumnTurnsIntoCaretsOnTheKeys_data()
{
    QTest::addColumn<int>("key");
    QTest::newRow("left") << int(Qt::Key_Left);
    QTest::newRow("right") << int(Qt::Key_Right);
    QTest::newRow("up") << int(Qt::Key_Up);
    QTest::newRow("down") << int(Qt::Key_Down);
    QTest::newRow("home") << int(Qt::Key_Home);
    QTest::newRow("end") << int(Qt::Key_End);
    QTest::newRow("enter") << int(Qt::Key_Return);
    QTest::newRow("backspace") << int(Qt::Key_Backspace);
}

void TestColumnEditing::aColumnTurnsIntoCaretsOnTheKeys()
{
    QFETCH(int, key);
    setText("abcdef\nabcdef\nabcdef\nabcdef\nabcdef\n");
    selectColumn(1, 2, 3, 4);
    QTest::keyClick(area(), static_cast<Qt::Key>(key));
    QVERIFY(area()->send(SCI_SELECTIONISRECTANGLE) == 0);
    QCOMPARE(area()->send(SCI_GETSELECTIONS), 3);
}

void TestColumnEditing::escapeLeavesOneCaret()
{
    setText("abcdef\nabcdef\nabcdef\n");
    selectColumn(0, 1, 2, 3);
    QTest::keyClick(area(), Qt::Key_Escape);
    QCOMPARE(area()->send(SCI_GETSELECTIONS), 1);
    QVERIFY(area()->send(SCI_GETSELECTIONEMPTY) != 0);
    selectColumn(0, 1, 2, 3);
    QTest::keyClick(area(), Qt::Key_Right);  // carets now
    QCOMPARE(area()->send(SCI_GETSELECTIONS), 3);
    QTest::keyClick(area(), Qt::Key_Escape);
    QCOMPARE(area()->send(SCI_GETSELECTIONS), 1);
}

void TestColumnEditing::ctrlClickAddsCaretsThatAllType()
{
    setText("abc\nabc\nabc\n");
    QWidget *viewport = area()->viewport();
    QTest::mouseClick(viewport, Qt::LeftButton, Qt::NoModifier, pointAt(0, 1));
    QTest::mouseClick(viewport, Qt::LeftButton, Qt::ControlModifier, pointAt(2, 2));
    QCOMPARE(area()->send(SCI_GETSELECTIONS), 2);
    QTest::keyClicks(area(), "Q");
    QCOMPARE(text(), QByteArray("aQbc\nabc\nabQc\n"));
    QTest::keyClick(area(), Qt::Key_Backspace);
    QCOMPARE(text(), QByteArray("abc\nabc\nabc\n"));
}

void TestColumnEditing::deleteAtLineEndsRemovesTheWholeLineEnding()
{
    setText("ab\r\ncd\r\nef\r\n");
    area()->send(SCI_SETSELECTION, static_cast<Scintilla::uptr_t>(at(0, 2)), at(0, 2));
    area()->send(SCI_ADDSELECTION, static_cast<Scintilla::uptr_t>(at(1, 2)), at(1, 2));
    QTest::keyClick(area(), Qt::Key_Delete);
    QCOMPARE(text(), QByteArray("abcdef\r\n"));
}

void TestColumnEditing::pasteGivesEachCaretItsLine()
{
    setText("a\nb\nc\n");
    area()->send(SCI_SETSELECTION, static_cast<Scintilla::uptr_t>(at(0, 1)), at(0, 1));
    area()->send(SCI_ADDSELECTION, static_cast<Scintilla::uptr_t>(at(1, 1)), at(1, 1));
    area()->send(SCI_ADDSELECTION, static_cast<Scintilla::uptr_t>(at(2, 1)), at(2, 1));
    QApplication::clipboard()->setText("1\n2\n3\n");
    run(Command::Paste);
    QCOMPARE(text(), QByteArray("a1\nb2\nc3\n"));
    // The carets stay after their lines, and it was one undo step.
    QCOMPARE(area()->send(SCI_GETSELECTIONNCARET, 2), at(2, 2));
    area()->send(SCI_UNDO);
    QCOMPARE(text(), QByteArray("a\nb\nc\n"));
    // Another number of lines goes in whole at every caret.
    area()->send(SCI_SETSELECTION, static_cast<Scintilla::uptr_t>(at(0, 1)), at(0, 1));
    area()->send(SCI_ADDSELECTION, static_cast<Scintilla::uptr_t>(at(2, 1)), at(2, 1));
    area()->send(SCI_ADDSELECTION, static_cast<Scintilla::uptr_t>(at(1, 1)), at(1, 1));
    QApplication::clipboard()->setText("xy");
    run(Command::Paste);
    QCOMPARE(text(), QByteArray("axy\nbxy\ncxy\n"));
}

void TestColumnEditing::pasteIntoAColumnFillsShortRows()
{
    setText("abcdef\nab\nabcdef\n");
    selectColumn(0, 4, 2, 4);
    QApplication::clipboard()->setText("1\n2\n3");
    run(Command::Paste);
    QCOMPARE(text(), QByteArray("abcd1ef\nab  2\nabcd3ef\n"));
}

void TestColumnEditing::outsideAColumnTheCaretStaysInTheText()
{
    setText("abcdef\nab\n");
    area()->send(SCI_GOTOPOS, at(0, 5));
    area()->send(SCI_CHOOSECARETX);
    QTest::keyClick(area(), Qt::Key_Down);
    QCOMPARE(area()->send(SCI_GETCURRENTPOS), at(1, 2));
    QCOMPARE(area()->send(SCI_GETSELECTIONNCARETVIRTUALSPACE, 0), 0);
}

void TestColumnEditing::beginEndSelectSelectsFromTheStartToTheCaret()
{
    setText("abcdef\nabcdef\n");
    area()->send(SCI_GOTOPOS, at(0, 2));
    run(Command::BeginEndSelect);
    area()->send(SCI_GOTOPOS, at(1, 3));
    run(Command::BeginEndSelect);
    QVERIFY(area()->send(SCI_SELECTIONISRECTANGLE) == 0);
    QCOMPARE(area()->send(SCI_GETSELECTIONSTART), at(0, 2));
    QCOMPARE(area()->send(SCI_GETSELECTIONEND), at(1, 3));
    QCOMPARE(area()->send(SCI_GETCURRENTPOS), at(1, 3));
}

void TestColumnEditing::beginEndSelectInColumnModeSelectsAColumn()
{
    setText("abcdef\nab\nabcdef\n");
    area()->send(SCI_GOTOPOS, at(0, 1));
    run(Command::BeginEndSelectColumn);
    area()->send(SCI_GOTOPOS, at(2, 4));
    run(Command::BeginEndSelectColumn);
    QVERIFY(area()->send(SCI_SELECTIONISRECTANGLE) != 0);
    QCOMPARE(area()->send(SCI_GETSELECTIONS), 3);
    QCOMPARE(selectionText(0), QByteArray("bcd"));
    QCOMPARE(selectionText(1), QByteArray("b"));  // the short row up to its end
    QCOMPARE(selectionText(2), QByteArray("bcd"));
}

void TestColumnEditing::theStartedItemIsCheckedAndTheOtherGreyed()
{
    QAction *stream = m_window->actionFor(Command::BeginEndSelect);
    QAction *column = m_window->actionFor(Command::BeginEndSelectColumn);
    QVERIFY(stream->isEnabled() && column->isEnabled());
    QVERIFY(!stream->isChecked() && !column->isChecked());
    run(Command::BeginEndSelectColumn);
    QVERIFY(column->isChecked());
    QVERIFY(!stream->isEnabled());
    run(Command::BeginEndSelectColumn);
    QVERIFY(!column->isChecked());
    QVERIFY(stream->isEnabled());
    run(Command::BeginEndSelect);
    QVERIFY(stream->isChecked());
    QVERIFY(!column->isEnabled());
}

void TestColumnEditing::eachTabKeepsItsOwnStart()
{
    QAction *stream = m_window->actionFor(Command::BeginEndSelect);
    DocumentTabs *tabs = m_window->documentTabs();
    Document *first = tabs->current();
    run(Command::BeginEndSelect);
    Document *second = m_window->fileCommands()->newFile();
    QCOMPARE(tabs->current(), second);
    QVERIFY(!stream->isChecked());  // the new tab has no start
    tabs->setCurrent(first);
    QVERIFY(stream->isChecked());
    m_window->fileCommands()->close(first);
    QVERIFY(!stream->isChecked());
}

void TestColumnEditing::columnModeShowsTheTip()
{
    QString title;
    QString message;
    QTimer::singleShot(0, this, [&] {
        auto *box = qobject_cast<CDialogBox *>(CWindowBlocker::current());
        QVERIFY(box != nullptr);
        title = box->windowTitle();
        message = box->text();
        box->accept();
    });
    run(Command::ColumnModeTip);
    QCOMPARE(title, QString("Column Mode Tip"));
    QCOMPARE(message, columnModeTipText());
    QVERIFY(message.startsWith("There are 3 ways to switch to column-select mode:\n\n1. (Keyboard and Mouse)  Hold Alt"));
    QVERIFY(message.endsWith("       execute \"Begin/End Select in Column Mode\" command again"));
}

QTEST_MAIN(TestColumnEditing)
#include "test_column_editing.moc"
