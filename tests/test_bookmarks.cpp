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
#include "documents/file_commands.h"
#include "documents/margin_marks.h"
#include "main_window.h"
#include "menu_table.h"
#include "preferences.h"
#include "search/text_search.h"
#include "settings/appearance.h"
#include "settings_pages/margins_page.h"
#include "chrono/sections_window/c_settings_window.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QCheckBox>
#include <QClipboard>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_bookmarks.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.3.130: A changed line has the change colour of Chrono Light
// v0.2.70: Initial release

using namespace chrono_text;

using text_search::Range;
using Lines = std::vector<bookmarks::Line>;

// Search › Bookmark and Search › Change History, with their margins.
class TestBookmarks : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void aBookmarkIsSetAndCleared();
    void severalLinesAreToggledTogether();
    void aClickInTheMarginToggles();
    void theCommandsGoRound();
    void linesAreCutCopiedAndRemoved();
    void theLastLineGoesAsAWhole();
    void otherLinesAreRemoved();
    void linesAreReplaced();
    void aReadOnlyTextStays();
    void bookmarksAreKeptWithTheOpenFiles();
    void readingTheFileAgainKeepsThem();
    void changedLinesAreFoundByBlock();
    void theColoursFollowSavingAndUndo();
    void clearingAsksAndKeepsTheStateRight();
    void theSettingsShowAndHideThem();

private:
    void startProgram();
    void endProgram();
    ScintillaEditBase *area() const { return m_window->textArea(); }
    Document *document() const { return m_window->documentTabs()->current(); }
    Scintilla::sptr_t ask(unsigned int message, Scintilla::uptr_t first = 0, Scintilla::sptr_t second = 0) const { return area()->send(message, first, second); }
    void write(const QByteArray &text) const { document()->setTextFromFile(text); }
    QByteArray text() const { return document()->bytes(); }
    void mark(const Lines &lines) const { bookmarks::add(area(), lines); }
    Lines marked() const { return bookmarks::lines(area()); }
    void select(Scintilla::uptr_t start, Scintilla::sptr_t end) const { ask(SCI_SETSEL, start, end); }
    Range selected() const { return text_search::selection(area()); }
    void run(Command command) const { m_window->actionFor(command)->trigger(); }
    void insert(Scintilla::uptr_t place, const char *words) const { ask(SCI_INSERTTEXT, place, reinterpret_cast<Scintilla::sptr_t>(words)); }
    bool hasMark(Scintilla::uptr_t line, int marker) const { return (ask(SCI_MARKERGET, line) & (1 << marker)) != 0; }
    static QString clipboard() { return QApplication::clipboard()->text(); }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<Preferences> m_preferences;
};

void TestBookmarks::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    setUpApplication();
}

void TestBookmarks::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    startProgram();
}

void TestBookmarks::cleanup()
{
    endProgram();
    m_folder.reset();
}

void TestBookmarks::startProgram()
{
    endProgram();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.conf"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), m_folder->filePath("backup"));
    m_preferences = std::make_unique<Preferences>(*m_window, *m_appearance, *m_settings);
    m_window->show();
    m_window->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
}

void TestBookmarks::endProgram()
{
    m_preferences.reset();
    if (m_window != nullptr)
        m_window->close();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
}

void TestBookmarks::aBookmarkIsSetAndCleared()
{
    write("a\nb\nc\nd");
    select(2, 2);
    run(Command::ToggleBookmark);
    QCOMPARE(marked(), Lines({1}));
    insert(0, "new\n");  // it moves along with its line
    QCOMPARE(marked(), Lines({2}));
    QVERIFY(ask(SCI_CANUNDO) != 0);
    ask(SCI_GOTOLINE, 2);
    run(Command::ToggleBookmark);
    QCOMPARE(marked(), Lines());
    mark({0, 3});
    run(Command::InverseBookmarks);
    QCOMPARE(marked(), Lines({1, 2, 4}));
    run(Command::ClearBookmarks);
    QCOMPARE(marked(), Lines());
}

void TestBookmarks::severalLinesAreToggledTogether()
{
    write("a\nb\nc\nd");
    mark({1});
    select(0, 4);  // up to the start of the third line
    run(Command::ToggleBookmark);
    QCOMPARE(marked(), Lines({0}));
    select(1, 5);
    run(Command::ToggleBookmark);
    QCOMPARE(marked(), Lines({1, 2}));
}

void TestBookmarks::aClickInTheMarginToggles()
{
    write("a\nb\nc");
    const int x = static_cast<int>(ask(SCI_GETMARGINWIDTHN, 0) + ask(SCI_GETMARGINWIDTHN, 1) / 2);
    const int y = static_cast<int>(ask(SCI_POINTYFROMPOSITION, 0, 2) + ask(SCI_TEXTHEIGHT) / 2);
    QVERIFY(ask(SCI_GETMARGINWIDTHN, 1) > 5);
    QTest::mouseClick(area()->viewport(), Qt::LeftButton, {}, QPoint(x, y));
    QCOMPARE(marked(), Lines({1}));
    QCOMPARE(selected(), Range({0, 0}));
    QTest::qWait(QApplication::doubleClickInterval() + 50);
    QTest::mouseClick(area()->viewport(), Qt::LeftButton, {}, QPoint(x, y));
    QCOMPARE(marked(), Lines());
}

void TestBookmarks::theCommandsGoRound()
{
    write("a\nb\nc\nd\ne");
    select(4, 4);
    for (const Command command : {Command::NextBookmark, Command::PreviousBookmark}) {
        run(command);
        QCOMPARE(selected(), Range({4, 4}));
    }
    mark({1, 3});
    run(Command::NextBookmark);
    QCOMPARE(selected(), Range({6, 6}));
    run(Command::NextBookmark);
    QCOMPARE(selected(), Range({2, 2}));
    run(Command::PreviousBookmark);
    QCOMPARE(selected(), Range({6, 6}));
    run(Command::PreviousBookmark);
    QCOMPARE(selected(), Range({2, 2}));
    ask(SCI_HIDELINES, 3, 3);
    run(Command::NextBookmark);
    QVERIFY(ask(SCI_GETLINEVISIBLE, 3) != 0);
}

void TestBookmarks::linesAreCutCopiedAndRemoved()
{
    QApplication::clipboard()->setText("old");
    const QByteArray before = "a\r\nb\r\nc\r\nd\r\n";
    write(before);
    for (const Command command : {Command::CopyBookmarkedLines, Command::CutBookmarkedLines, Command::RemoveBookmarkedLines, Command::RemoveOtherLines,
                                  Command::ReplaceBookmarkedLines}) {
        run(command);
        QCOMPARE(text(), before);
        QCOMPARE(clipboard(), QString("old"));
    }
    QVERIFY(!document()->isUnsaved());
    mark({0, 2, 3});
    run(Command::CopyBookmarkedLines);
    QCOMPARE(clipboard(), QString("a\r\nc\r\nd\r\n"));
    QCOMPARE(text(), before);
    QCOMPARE(marked(), Lines({0, 2, 3}));
    QApplication::clipboard()->setText("old");
    run(Command::RemoveBookmarkedLines);
    QCOMPARE(text(), QByteArray("b\r\n"));
    QCOMPARE(clipboard(), QString("old"));
    QCOMPARE(marked(), Lines());
    run(Command::Undo);
    QCOMPARE(text(), before);
    mark({1});
    run(Command::CutBookmarkedLines);
    QCOMPARE(text(), QByteArray("a\r\nc\r\nd\r\n"));
    QCOMPARE(clipboard(), QString("b\r\n"));
    QCOMPARE(marked(), Lines());
}

void TestBookmarks::theLastLineGoesAsAWhole()
{
    write("a\nb\nc");
    mark({1, 2});
    run(Command::RemoveBookmarkedLines);
    QCOMPARE(text(), QByteArray("a"));
    write("a\nb\n");
    run(Command::ClearBookmarks);
    mark({0, 1, 2});
    run(Command::RemoveBookmarkedLines);
    QCOMPARE(text(), QByteArray());
}

void TestBookmarks::otherLinesAreRemoved()
{
    write("a\nb\nc\nd\ne\n");
    mark({1, 3});
    run(Command::RemoveOtherLines);
    QCOMPARE(text(), QByteArray("b\nd\n"));
    QCOMPARE(marked(), Lines({0, 1}));
    run(Command::Undo);
    QCOMPARE(text(), QByteArray("a\nb\nc\nd\ne\n"));
    write("a\nb");
    run(Command::ClearBookmarks);
    mark({0});
    run(Command::RemoveOtherLines);
    QCOMPARE(text(), QByteArray("a"));
    QCOMPARE(marked(), Lines({0}));
}

void TestBookmarks::linesAreReplaced()
{
    write("a\r\nbbb\r\nc");
    mark({0, 2});
    QApplication::clipboard()->setText("one\ntwo\n");  // as a copied line
    run(Command::ReplaceBookmarkedLines);
    QCOMPARE(text(), QByteArray("one\r\ntwo\r\nbbb\r\none\r\ntwo"));
    QCOMPARE(marked(), Lines({0, 3}));
    run(Command::Undo);
    QCOMPARE(text(), QByteArray("a\r\nbbb\r\nc"));
    QCOMPARE(marked(), Lines({0, 2}));
}

void TestBookmarks::aReadOnlyTextStays()
{
    write("a\nb\n");
    mark({0});
    QApplication::clipboard()->setText("old");
    ask(SCI_SETREADONLY, 1);
    for (const Command command : {Command::CutBookmarkedLines, Command::RemoveBookmarkedLines, Command::RemoveOtherLines, Command::ReplaceBookmarkedLines})
        run(command);
    QCOMPARE(text(), QByteArray("a\nb\n"));
    QCOMPARE(marked(), Lines({0}));
    QCOMPARE(clipboard(), QString("old"));
}

void TestBookmarks::bookmarksAreKeptWithTheOpenFiles()
{
    const QString path = m_folder->filePath("file.txt");
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("a\nb\nc\nd\n");
    file.close();
    write("new\ntext\n");
    insert(0, "my ");
    mark({1});
    QVERIFY(m_window->fileCommands()->openPath(path) != nullptr);
    mark({0, 3});
    startProgram();
    QCOMPARE(m_window->documentTabs()->count(), 2);
    QCOMPARE(document()->path(), path);
    QCOMPARE(marked(), Lines({0, 3}));
    QCOMPARE(bookmarks::lines(m_window->documentTabs()->documents().front()->textArea()), Lines({1}));
    QVERIFY(!document()->isUnsaved());
    // The file became shorter meanwhile.
    m_window->close();
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("a\nb");
    file.close();
    startProgram();
    QCOMPARE(marked(), Lines({0}));
}

void TestBookmarks::readingTheFileAgainKeepsThem()
{
    const QString path = m_folder->filePath("file.txt");
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("a\nb\nc\n");
    file.close();
    QVERIFY(m_window->fileCommands()->openPath(path) != nullptr);
    mark({2});
    run(Command::ReloadFromDisk);
    QCOMPARE(marked(), Lines({2}));
    QCOMPARE(text(), QByteArray("a\nb\nc\n"));
}

void TestBookmarks::changedLinesAreFoundByBlock()
{
    write("a\nb\nc\nd\ne\nf\n");
    select(4, 4);
    for (const Command command : {Command::NextChange, Command::PreviousChange}) {
        run(command);
        QCOMPARE(selected(), Range({4, 4}));
    }
    insert(2, "x");   // b
    insert(5, "x");   // c, the same block
    insert(11, "x");  // f is far enough away
    ask(SCI_GOTOLINE, 0);
    run(Command::NextChange);
    QCOMPARE(ask(SCI_LINEFROMPOSITION, static_cast<Scintilla::uptr_t>(selected().start)), 1);
    run(Command::NextChange);
    QCOMPARE(ask(SCI_LINEFROMPOSITION, static_cast<Scintilla::uptr_t>(selected().start)), 4);
    run(Command::NextChange);
    QCOMPARE(ask(SCI_LINEFROMPOSITION, static_cast<Scintilla::uptr_t>(selected().start)), 1);
    ask(SCI_GOTOLINE, 2);  // inside the first block
    run(Command::PreviousChange);
    QCOMPARE(ask(SCI_LINEFROMPOSITION, static_cast<Scintilla::uptr_t>(selected().start)), 4);
    run(Command::PreviousChange);
    QCOMPARE(ask(SCI_LINEFROMPOSITION, static_cast<Scintilla::uptr_t>(selected().start)), 1);
}

void TestBookmarks::theColoursFollowSavingAndUndo()
{
    write("a\nb\n");
    QVERIFY(!hasMark(1, SC_MARKNUM_HISTORY_MODIFIED));
    insert(2, "x");
    QVERIFY(hasMark(1, SC_MARKNUM_HISTORY_MODIFIED));
    document()->markSaved();
    QVERIFY(hasMark(1, SC_MARKNUM_HISTORY_SAVED));
    run(Command::Undo);
    QVERIFY(hasMark(1, SC_MARKNUM_HISTORY_REVERTED_TO_ORIGIN));
    write("a\nb\n");
    QVERIFY(!hasMark(1, SC_MARKNUM_HISTORY_REVERTED_TO_ORIGIN));
    // The colour is the theme's.
    QCOMPARE(ask(SCI_INDICGETFORE, INDICATOR_HISTORY_MODIFIED_INSERTION), 0xD39020);  // red, green and blue the other way round
}

void TestBookmarks::clearingAsksAndKeepsTheStateRight()
{
    Answer answer = Answer::Cancel;
    int asked = 0;
    m_window->fileCommands()->setAsker([&](QWidget *, const Question &question) {
        ++asked;
        Q_ASSERT(question.defaultAnswer == Answer::Cancel);
        return question.title == "Clear Change History" ? answer : Answer::No;
    });
    write("a\nb\n");
    run(Command::ClearChanges);  // there is nothing to clear
    QCOMPARE(asked, 0);
    insert(0, "x");
    run(Command::ClearChanges);
    QCOMPARE(asked, 1);
    QVERIFY(hasMark(0, SC_MARKNUM_HISTORY_MODIFIED));
    answer = Answer::Clear;
    run(Command::ClearChanges);
    QVERIFY(!hasMark(0, SC_MARKNUM_HISTORY_MODIFIED));
    QVERIFY(ask(SCI_CANUNDO) == 0);
    QCOMPARE(text(), QByteArray("xa\nb\n"));
    QVERIFY(document()->isUnsaved());
    insert(0, "y");
    QVERIFY(hasMark(0, SC_MARKNUM_HISTORY_MODIFIED));
    run(Command::Undo);
    QVERIFY(document()->isUnsaved());
    document()->markSaved();
    insert(0, "y");
    document()->markSaved();
    run(Command::ClearChanges);
    QVERIFY(!document()->isUnsaved());
}

void TestBookmarks::theSettingsShowAndHideThem()
{
    write("a\nb\n");
    mark({1});
    insert(0, "x");
    m_preferences->open();
    auto *page = m_preferences->window()->findChild<MarginsPage *>();
    QVERIFY(page != nullptr);
    QVERIFY(page->bookmarksBox()->isChecked() && page->changesInMarginBox()->isChecked() && !page->changesInTextBox()->isChecked());
    QVERIFY(page->bookmarksBox()->isEnabled() && page->changesInMarginBox()->isEnabled() && page->changesInTextBox()->isEnabled());
    QVERIFY(ask(SCI_GETMARGINWIDTHN, 1) > 0 && ask(SCI_GETMARGINWIDTHN, 2) > 0);
    page->bookmarksBox()->click();
    page->changesInMarginBox()->click();
    page->changesInTextBox()->click();
    QCOMPARE(ask(SCI_GETMARGINWIDTHN, 1), 0);
    QCOMPARE(ask(SCI_GETMARGINWIDTHN, 2), 0);
    QCOMPARE(ask(SCI_MARKERSYMBOLDEFINED, bookmarks::marker), SC_MARK_EMPTY);  // else it would colour the line
    QVERIFY((ask(SCI_GETCHANGEHISTORY) & SC_CHANGE_HISTORY_INDICATORS) != 0);
    QCOMPARE(marked(), Lines({1}));
    ask(SCI_GOTOLINE, 2);
    run(Command::NextChange);  // the commands work in any case
    QCOMPARE(selected(), Range({0, 0}));
    page->save();
    startProgram();
    QCOMPARE(ask(SCI_GETMARGINWIDTHN, 1), 0);
    QCOMPARE(marked(), Lines({1}));
    m_preferences->open();
    page = m_preferences->window()->findChild<MarginsPage *>();
    page->restoreDefaults();
    QVERIFY(ask(SCI_GETMARGINWIDTHN, 1) > 0 && ask(SCI_GETMARGINWIDTHN, 2) > 0);
    QCOMPARE(ask(SCI_GETCHANGEHISTORY) & SC_CHANGE_HISTORY_INDICATORS, 0);
}

QTEST_MAIN(TestBookmarks)
#include "test_bookmarks.moc"
