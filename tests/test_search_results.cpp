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

#include "files_on_disk/shown_path.h"
#include "application_setup.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "main_window.h"
#include "menu_table.h"
#include "preferences.h"
#include "search/find_window.h"
#include "search/finder.h"
#include "search/result_line.h"
#include "search/text_search.h"
#include "search_results/find_all.h"
#include "search_results/found_text.h"
#include "search_results/moving_places.h"
#include "search_results/result_list.h"
#include "search_results/results_panel.h"
#include "search_results/search_in_results_window.h"
#include "settings/appearance.h"
#include "settings_pages/search_page.h"
#include "chrono/sections_window/c_settings_window.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QCheckBox>
#include <QClipboard>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>
#include <QToolButton>

#include <memory>

// --- Version ------------------------------------------------------------
// test_search_results.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Paths are shown as Windows writes them
// v1.0.133: Uses the Chrono C++ library
// v0.2.73: Up to 2,000 bytes of a long line
// v0.2.72: Initial release

using namespace chrono_text;

using text_search::Range;

// Find All, the panel Search Results and its list.
class TestSearchResults : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void placesMoveWithTheText();
    void theCurrentDocumentIsSearched();
    void everyDocumentIsSearched();
    void onlyTheSelectionIsSearched();
    void theModesAndTicksShow();
    void aLineWithTwoMatches();
    void aLongLineIsCut();
    void nothingFoundLeavesFindOpen();
    void aResultOpens();
    void resultsFollowTheText();
    void aClosedFileOpensAgain();
    void theKeysGoRound();
    void theListFolds();
    void whatIsSelectedIsCopied();
    void deleteTakesResultsOut();
    void theMenu();
    void resultsAreSearchedAgain();
    void aLongSearchRunsBeside();
    void thePanelClosesAndKeepsItsHeight();
    void thePanelComesLoose();

private:
    void startProgram();
    void endProgram();
    ScintillaEditBase *area() const { return m_window->textArea(); }
    Document *document() const { return m_window->documentTabs()->current(); }
    void write(const QByteArray &text) const { document()->setTextFromFile(text); }
    Document *openFile(const QString &name, const QByteArray &text) const;
    QString path(const QString &name) const { return QFileInfo(m_folder->filePath(name)).absoluteFilePath(); }
    ResultsPanel *panel() const { return m_window->resultsPanel(); }
    ResultList *list() const { return panel()->list(); }
    Scintilla::sptr_t askList(unsigned int message, Scintilla::uptr_t first = 0, Scintilla::sptr_t second = 0) const { return list()->textArea()->send(message, first, second); }
    QStringList rows() const;
    // The words with the color of a match in a row.
    QString matchesIn(int row) const;
    void findAll(const QString &text, bool isInAll = false, const std::function<void(FindWindow *)> &choose = {}) const;
    void goToRow(int row) const { askList(SCI_GOTOLINE, static_cast<Scintilla::uptr_t>(row)); }
    QString selected() const { return text_search::textOf(area(), text_search::selection(area())); }
    qint64 caretLine() const { return area()->send(SCI_LINEFROMPOSITION, static_cast<Scintilla::uptr_t>(area()->send(SCI_GETCURRENTPOS))) + 1; }
    void run(Command command) const { m_window->actionFor(command)->trigger(); }
    void choose(const QString &item) const;
    static QPushButton *button(const QWidget *in, const QString &text);

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<Preferences> m_preferences;
};

void TestSearchResults::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    setUpApplication();
}

void TestSearchResults::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    startProgram();
}

void TestSearchResults::cleanup()
{
    endProgram();
    m_folder.reset();
}

void TestSearchResults::startProgram()
{
    endProgram();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.conf"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), m_folder->filePath("backup"));
    m_preferences = std::make_unique<Preferences>(*m_window, *m_appearance, *m_settings);
    m_window->resize(800, 600);
    m_window->show();
    m_window->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
}

void TestSearchResults::endProgram()
{
    m_preferences.reset();
    if (m_window != nullptr)
        m_window->close();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
}

Document *TestSearchResults::openFile(const QString &name, const QByteArray &text) const
{
    QFile file(path(name));
    if (file.open(QIODevice::WriteOnly))
        file.write(text);
    file.close();
    return m_window->fileCommands()->openPath(file.fileName());
}

QStringList TestSearchResults::rows() const
{
    QByteArray text(static_cast<qsizetype>(askList(SCI_GETLENGTH)) + 1, '\0');
    askList(SCI_GETTEXT, static_cast<Scintilla::uptr_t>(text.size()), reinterpret_cast<Scintilla::sptr_t>(text.data()));
    text.chop(1);
    return QString::fromUtf8(text).split('\n', Qt::SkipEmptyParts);
}

QString TestSearchResults::matchesIn(int row) const
{
    QByteArray text;
    const auto line = static_cast<Scintilla::uptr_t>(row);
    for (auto place = askList(SCI_POSITIONFROMLINE, line); place < askList(SCI_GETLINEENDPOSITION, line); ++place) {
        const auto at = static_cast<Scintilla::uptr_t>(place);
        if (askList(SCI_GETSTYLEINDEXAT, at) == result_style::match)
            text += static_cast<char>(askList(SCI_GETCHARAT, at));
        else if (!text.isEmpty() && !text.endsWith('|'))
            text += '|';
    }
    return QString::fromUtf8(text);
}

QPushButton *TestSearchResults::button(const QWidget *in, const QString &text)
{
    for (QPushButton *each : in->findChildren<QPushButton *>()) {
        if (each->text().remove('&') == text)
            return each;
    }
    return nullptr;
}

void TestSearchResults::findAll(const QString &text, bool isInAll, const std::function<void(FindWindow *)> &choose) const
{
    run(Command::Find);
    FindWindow *window = m_window->finder()->window();
    window->setText(text);
    if (choose)
        choose(window);
    button(window, isInAll ? "Find All in All Opened Documents" : "Find All in Current Document")->click();
}

void TestSearchResults::choose(const QString &item) const
{
    QPointer<QMenu> menu = panel()->showMenu(QPoint(10, 10));
    for (QAction *action : menu->actions()) {
        if (action->text() == item)
            action->trigger();
    }
    menu->close();
}

void TestSearchResults::placesMoveWithTheText()
{
    MovingPlaces places;
    places.set({2, 5, 5, 8, 20, 23});
    const auto all = [&places] {
        std::vector<Range> ranges;
        for (std::size_t index = 0; index < places.count(); ++index)
            ranges.push_back(places.at(index));
        return ranges;
    };
    places.insert(0, 10);
    QCOMPARE(all(), std::vector<Range>({{12, 15}, {15, 18}, {30, 33}}));
    places.insert(15, 1);  // between two
    QCOMPARE(all(), std::vector<Range>({{12, 15}, {16, 19}, {31, 34}}));
    places.insert(32, 2);  // inside one
    QCOMPARE(all(), std::vector<Range>({{12, 15}, {16, 19}, {31, 36}}));
    places.remove(0, 12);
    QCOMPARE(all(), std::vector<Range>({{0, 3}, {4, 7}, {19, 24}}));
    places.remove(2, 3);  // the end of one and the start of the next
    QCOMPARE(all(), std::vector<Range>({{0, 2}, {2, 4}, {16, 21}}));
    places.insert(100, 5);
    QCOMPARE(all(), std::vector<Range>({{0, 2}, {2, 4}, {16, 21}}));
    places.remove(16, 5);  // a match gets another text
    places.insert(16, 3);
    QCOMPARE(all(), std::vector<Range>({{0, 2}, {2, 4}, {16, 19}}));
}

void TestSearchResults::theCurrentDocumentIsSearched()
{
    for (const Command command : {Command::SearchResultsWindow, Command::NextResult, Command::PreviousResult})
        QVERIFY(!m_window->actionFor(command)->isEnabled());
    write("one two\r\nno\r\nOne three one\r\n");
    QVERIFY(!panel()->isVisible());
    findAll("one");
    QVERIFY(panel()->isVisible());
    QVERIFY(!m_window->finder()->window()->isVisible());
    QTRY_VERIFY(list()->textArea()->hasFocus());
    QCOMPARE(rows(), QStringList({"Search \"one\" (3 hits in 1 file of 1 searched) [Normal]", " new 1 (3 hits)", "\tLine 1: one two", "\tLine 3: One three one",
                                  "\tLine 3: One three one"}));
    QCOMPARE(matchesIn(2), QString("one|"));
    QCOMPARE(matchesIn(3), QString("One|"));
    QCOMPARE(matchesIn(4), QString("one"));
    for (const Command command : {Command::SearchResultsWindow, Command::NextResult, Command::PreviousResult})
        QVERIFY(m_window->actionFor(command)->isEnabled());
    QVERIFY(!document()->isUnsaved());
    findAll("two");  // the newest comes on top
    QCOMPARE(rows().size(), 8);
    QCOMPARE(rows().first(), QString("Search \"two\" (1 hit in 1 file of 1 searched) [Normal]"));
    QCOMPARE(rows()[1], QString(" new 1 (1 hit)"));
    QCOMPARE(matchesIn(5), QString("one|"));  // the colors moved along
}

void TestSearchResults::everyDocumentIsSearched()
{
    write("a garden\n");
    openFile("b.txt", "nothing\n");
    openFile("c.txt", "x\n\n garden garden\n");
    findAll("garden", true);
    QCOMPARE(rows(), QStringList({"Search \"garden\" (3 hits in 2 files of 3 searched) [Normal]", " new 1 (1 hit)", "\tLine 1: a garden", " " + shownPath(path("c.txt")) + " (2 hits)",
                                  "\tLine 3:  garden garden", "\tLine 3:  garden garden"}));
}

void TestSearchResults::onlyTheSelectionIsSearched()
{
    write("one one\none one\n");
    area()->send(SCI_SETSEL, 4, 11);
    findAll("one");
    QCOMPARE(rows().first(), QString("Search \"one\" (4 hits in 1 file of 1 searched) [Normal]"));
    run(Command::Find);
    area()->send(SCI_SETSEL, 4, 11);
    FindWindow *window = m_window->finder()->window();
    window->setText("one");
    window->searchInSelection(true);
    button(window, "Find All in Current Document")->click();
    QCOMPARE(rows().first(), QString("Search \"one\" (2 hits in 1 file of 1 searched) [Normal]"));
}

void TestSearchResults::theModesAndTicksShow()
{
    write("one ONE ones\n\xc3\x89" "cole \xc3\xa9" "cole\n");
    const auto with = [](SearchMode mode, bool matchesCase, bool isWholeWord) {
        return [=](FindWindow *window) {
            SearchOptions options;
            options.mode = mode;
            options.matchesCase = matchesCase;
            options.isWholeWord = isWholeWord;
            window->showChoices(options, window->transparency());
        };
    };
    findAll("one", false, with(SearchMode::Normal, true, true));
    QCOMPARE(rows().first(), QString("Search \"one\" (1 hit in 1 file of 1 searched) [Normal: Case/Word]"));
    findAll("one", false, with(SearchMode::Normal, false, true));
    QCOMPARE(rows().first(), QString("Search \"one\" (2 hits in 1 file of 1 searched) [Normal: Word]"));
    findAll("\\n", false, with(SearchMode::Extended, true, false));
    QCOMPARE(rows().first(), QString("Search \"\\n\" (2 hits in 1 file of 1 searched) [Extended: Case]"));
    findAll("o.e", false, with(SearchMode::RegularExpression, true, true));  // whole word is grey there
    QCOMPARE(rows().first(), QString("Search \"o.e\" (4 hits in 1 file of 1 searched) [Regular expression: Case]"));
    findAll(QString::fromUtf8("\xc3\xa9" "cole"), false, with(SearchMode::Normal, false, true));  // as Find does
    QCOMPARE(rows().first(), QString::fromUtf8("Search \"\xc3\xa9" "cole\" (2 hits in 1 file of 1 searched) [Normal: Word]"));
}

void TestSearchResults::aLineWithTwoMatches()
{
    write("one two one\none\n");
    m_preferences->open();
    auto *page = m_preferences->window()->findChild<SearchPage *>();
    QVERIFY(page->oneResultBox()->isChecked() && page->oneResultBox()->isEnabled());
    QVERIFY(!page->staysOpenBox()->isChecked() && page->staysOpenBox()->isEnabled());
    page->oneResultBox()->click();
    page->staysOpenBox()->click();
    page->save();
    m_preferences->window()->close();
    findAll("one");
    QVERIFY(m_window->finder()->window()->isVisible());
    QCOMPARE(m_window->finder()->window()->result()->text(), QString("Find All: 3 hits in 1 file of 1 searched"));
    QCOMPARE(rows(), QStringList({"Search \"one\" (3 hits in 1 file of 1 searched) [Normal]", " new 1 (3 hits)", "\tLine 1: one two one", "\tLine 2: one"}));
    QCOMPARE(matchesIn(2), QString("one|one"));
    for (const int wanted : {0, 8, 12, 0}) {
        run(Command::NextResult);
        QCOMPARE(text_search::selection(area()), Range({wanted, wanted + 3}));
    }
    for (const int wanted : {12, 8, 0}) {
        run(Command::PreviousResult);
        QCOMPARE(text_search::selection(area()), Range({wanted, wanted + 3}));
    }
}

void TestSearchResults::aLongLineIsCut()
{
    write(QByteArray(3000, 'a') + " garden " + QByteArray(3000, 'b') + "\ngarden " + QByteArray(3000, 'c') + "\n" + QByteArray(1500, 'd') + " garden\n");
    findAll("garden");
    QVERIFY(rows()[2].startsWith("\tLine 1: ...aaa") && rows()[2].endsWith("bbb..."));
    QVERIFY(rows()[2].size() > 2000 && rows()[2].size() < 2040 && rows()[2].indexOf("garden") < 60);
    QCOMPARE(matchesIn(2), QString("garden|"));
    QVERIFY(rows()[3].startsWith("\tLine 2: garden ccc") && rows()[3].endsWith("ccc..."));
    QCOMPARE(rows()[4], "\tLine 3: " + QString(1500, 'd') + " garden");
    goToRow(2);
    QTest::keyClick(list()->textArea(), Qt::Key_Return);
    QCOMPARE(text_search::selection(area()), Range({3001, 3007}));
}

void TestSearchResults::nothingFoundLeavesFindOpen()
{
    write("text\n");
    findAll("garden", true);
    QCOMPARE(rows(), QStringList({"Search \"garden\" (0 hits in 0 files of 1 searched) [Normal]"}));
    QVERIFY(m_window->finder()->window()->isVisible());
    QVERIFY(m_window->finder()->window()->result()->text().startsWith("Find All: 0 hits in 0 files of 1 searched"));
    QVERIFY(m_window->actionFor(Command::SearchResultsWindow)->isEnabled());
    QVERIFY(!m_window->actionFor(Command::NextResult)->isEnabled());
    findAll("");  // nothing to search
    QCOMPARE(rows().size(), 1);
}

void TestSearchResults::aResultOpens()
{
    write("a garden\n");
    Document *first = document();
    openFile("b.txt", "x\ngarden garden\n");
    findAll("garden", true);
    goToRow(2);
    QTest::keyClick(list()->textArea(), Qt::Key_Return);
    QCOMPARE(document(), first);
    QCOMPARE(text_search::selection(area()), Range({2, 8}));
    QTRY_VERIFY(area()->hasFocus());
    // A double click, on the second match of the line.
    const auto place = askList(SCI_POSITIONFROMLINE, 5) + 12;
    const QPoint point(static_cast<int>(askList(SCI_POINTXFROMPOSITION, 0, place)), static_cast<int>(askList(SCI_POINTYFROMPOSITION, 0, place)) + 4);
    QTest::mouseClick(list()->textArea()->viewport(), Qt::LeftButton, {}, point);
    QTest::mouseDClick(list()->textArea()->viewport(), Qt::LeftButton, {}, point);
    QCOMPARE(document()->path(), path("b.txt"));
    QCOMPARE(text_search::selection(area()), Range({9, 15}));
}

void TestSearchResults::resultsFollowTheText()
{
    write("one\ntwo one\n");
    findAll("one");
    area()->send(SCI_INSERTTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("new lines\n\n"));
    goToRow(3);
    QTest::keyClick(list()->textArea(), Qt::Key_Return);
    QCOMPARE(text_search::selection(area()), Range({19, 22}));
    QCOMPARE(selected(), QString("one"));
    run(Command::Undo);
    run(Command::NextResult);
    QCOMPARE(text_search::selection(area()), Range({0, 3}));
}

void TestSearchResults::aClosedFileOpensAgain()
{
    Document *file = openFile("b.txt", "x\nthe garden\n");
    findAll("garden");
    m_window->documentTabs()->remove(file);
    QFile other(path("b.txt"));
    QVERIFY(other.open(QIODevice::WriteOnly));
    other.write("longer now\nthe green garden\n");  // the same line, another place
    other.close();
    run(Command::NextResult);
    QCOMPARE(document()->path(), path("b.txt"));
    QCOMPARE(selected(), QString("garden"));
    QCOMPARE(caretLine(), 2);
    m_window->documentTabs()->remove(document());
    QVERIFY(other.open(QIODevice::WriteOnly));
    other.write("short");
    other.close();
    run(Command::NextResult);
    QCOMPARE(text_search::selection(area()), Range({0, 0}));
    m_window->documentTabs()->remove(document());
    QVERIFY(QFile::remove(path("b.txt")));
    run(Command::NextResult);
    QCOMPARE(m_window->statusBar()->currentMessage(), QString("The file \"%1\" isn't there any more.").arg(shownPath(path("b.txt"))));
}

void TestSearchResults::theKeysGoRound()
{
    write("one\ntwo\none\n");
    findAll("two");
    findAll("one");
    run(Command::SearchResultsWindow);  // back to the text
    QTRY_VERIFY(area()->hasFocus());
    run(Command::SearchResultsWindow);
    QTRY_VERIFY(list()->textArea()->hasFocus());
    run(Command::SearchResultsWindow);
    QTRY_VERIFY(area()->hasFocus());
    for (const int line : {1, 3, 1}) {
        run(Command::NextResult);
        QCOMPARE(caretLine(), line);
        QVERIFY(area()->hasFocus());
    }
    run(Command::PreviousResult);
    QCOMPARE(caretLine(), 3);
    panel()->close();
    QVERIFY(m_window->actionFor(Command::NextResult)->isEnabled());
    run(Command::NextResult);
    QCOMPARE(caretLine(), 1);
    QVERIFY(!panel()->isVisible());
    run(Command::SearchResultsWindow);
    QVERIFY(panel()->isVisible());
}

void TestSearchResults::theListFolds()
{
    write("one\none\n");
    findAll("one");
    goToRow(1);
    QTest::keyClick(list()->textArea(), Qt::Key_Return);
    QCOMPARE(askList(SCI_GETLINEVISIBLE, 2), 0);
    QVERIFY(list()->textArea()->hasFocus());
    run(Command::NextResult);  // it opens what is folded
    QVERIFY(askList(SCI_GETLINEVISIBLE, 2) != 0);
    choose("Fold all");
    QCOMPARE(askList(SCI_GETLINEVISIBLE, 1), 0);
    choose("Unfold all");
    QVERIFY(askList(SCI_GETLINEVISIBLE, 3) != 0);
}

void TestSearchResults::whatIsSelectedIsCopied()
{
    write("a one\n");
    openFile("b.txt", "two\n  one\n");
    findAll("one", true);
    list()->textArea()->setFocus();
    goToRow(4);
    choose("Copy Selected Line(s)");
    QCOMPARE(QApplication::clipboard()->text(), QString("  one"));
    choose("Copy Selected Pathname(s)");
    QCOMPARE(QApplication::clipboard()->text(), shownPath(path("b.txt")));
    goToRow(0);
    choose("Copy Selected Line(s)");
    QCOMPARE(QApplication::clipboard()->text(), QString("a one\n  one"));
    QTest::keyClick(list()->textArea(), Qt::Key_A, Qt::ControlModifier);
    QTest::keyClick(list()->textArea(), Qt::Key_C, Qt::ControlModifier);
    QCOMPARE(QApplication::clipboard()->text().split('\n').size(), 6);
    QTest::keyClick(list()->textArea(), Qt::Key_V, Qt::ControlModifier);  // not into the text of the tab
    QCOMPARE(document()->bytes(), QByteArray("two\n  one\n"));
    m_window->documentTabs()->remove(document());
    goToRow(3);
    choose("Open Selected Pathname(s)");
    QCOMPARE(document()->path(), path("b.txt"));
}

void TestSearchResults::deleteTakesResultsOut()
{
    write("one\none\n");
    openFile("b.txt", "one\n");
    findAll("one", true);
    const auto remove = [this](int row) {
        list()->textArea()->setFocus();
        goToRow(row);
        QTest::keyClick(list()->textArea(), Qt::Key_Delete);
    };
    remove(2);
    QCOMPARE(rows(), QStringList({"Search \"one\" (2 hits in 2 files of 2 searched) [Normal]", " new 1 (1 hit)", "\tLine 2: one", " " + shownPath(path("b.txt")) + " (1 hit)", "\tLine 1: one"}));
    QCOMPARE(matchesIn(2), QString("one"));
    remove(4);  // with it goes its file
    QCOMPARE(rows(), QStringList({"Search \"one\" (1 hit in 1 file of 2 searched) [Normal]", " new 1 (1 hit)", "\tLine 2: one"}));
    run(Command::NextResult);
    QCOMPARE(document()->displayName(), QString("new 1"));
    QCOMPARE(caretLine(), 2);
    QCOMPARE(document()->bytes(), QByteArray("one\none\n"));
    findAll("one");
    remove(1);  // a file takes everything along
    QCOMPARE(rows().size(), 3);
    remove(0);
    QVERIFY(list()->isEmpty());
    QVERIFY(!m_window->actionFor(Command::NextResult)->isEnabled());
}

void TestSearchResults::theMenu()
{
    write("one\n");
    findAll("one");
    QPointer<QMenu> menu = panel()->showMenu(QPoint(10, 10));
    QStringList items;
    for (const QAction *action : menu->actions())
        items << action->text();
    items.removeAll(QString());
    QCOMPARE(items, QStringList({"Find in these search results...", "Fold all", "Unfold all", "Copy", "Copy Selected Line(s)", "Copy Selected Pathname(s)", "Select all",
                                 "Clear all", "Open Selected Pathname(s)", "Word wrap long lines", "Purge for every search"}));
    menu->close();
    choose("Word wrap long lines");
    choose("Purge for every search");
    QCOMPARE(askList(SCI_GETWRAPMODE), SC_WRAP_WORD);
    findAll("one");
    QCOMPARE(rows().size(), 3);
    choose("Clear all");
    QVERIFY(list()->isEmpty());
    startProgram();
    QCOMPARE(askList(SCI_GETWRAPMODE), SC_WRAP_WORD);
    QVERIFY(!panel()->isVisible());  // panels open again from step 13 on
    write("one\n");
    findAll("one");
    findAll("one");
    QCOMPARE(rows().size(), 3);
}

void TestSearchResults::resultsAreSearchedAgain()
{
    write("red rose red\nred tulip\nwhite Rose\n");
    findAll("red");
    QCOMPARE(rows().size(), 5);
    choose("Find in these search results...");
    auto *window = panel()->findChild<SearchInResultsWindow *>();
    QVERIFY(window != nullptr);
    QVERIFY(!button(window, "Find All")->isEnabled());
    window->findChild<QLineEdit *>("findWhat")->setText("rose");
    button(window, "Find All")->click();
    QCOMPARE(rows().mid(0, 3), QStringList({"Search \"rose\" (1 hit in 1 file of 1 searched) [Normal]", " new 1 (1 hit)", "\tLine 1: red rose red"}));
    QCOMPARE(matchesIn(2), QString("rose|"));
    QCOMPARE(rows().size(), 8);
    run(Command::NextResult);
    QCOMPARE(text_search::selection(area()), Range({4, 8}));
}

void TestSearchResults::aLongSearchRunsBeside()
{
    QByteArray text;
    const QByteArray line = "A line of the garden with some words in it, sixty characters.\n";
    while (text.size() < 60'000'000)
        text += line;
    write(text + "needle\n");
    findAll("needle");
    QVERIFY(m_window->finder()->window()->isVisible());
    QCOMPARE(m_window->finder()->window()->result()->text(), QString("Find All: searching..."));
    area()->send(SCI_INSERTTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("more\n"));  // typed meanwhile
    QTRY_VERIFY_WITH_TIMEOUT(!list()->isEmpty(), 10000);
    QCOMPARE(rows().size(), 3);
    run(Command::NextResult);
    QCOMPARE(selected(), QString("needle"));
    // Closing the window of Find stops it.
    findAll("needle");
    m_window->finder()->window()->close();
    QTest::qWait(300);
    QCOMPARE(rows().size(), 3);
}

void TestSearchResults::thePanelClosesAndKeepsItsHeight()
{
    write("one\n");
    findAll("one");
    QVERIFY(panel()->height() > 150 && panel()->height() < 250);
    QCOMPARE(panel()->width(), m_window->width());
    QVERIFY(panel()->geometry().bottom() < m_window->statusBar()->geometry().top());
    m_window->resizeDocks({panel()}, {300}, Qt::Vertical);
    QCoreApplication::processEvents();
    const int height = panel()->height();
    QVERIFY(height > 280);
    panel()->closeButton()->click();
    QVERIFY(!panel()->isVisible());
    QTRY_VERIFY(area()->hasFocus());
    run(Command::SearchResultsWindow);
    QTRY_COMPARE(panel()->height(), height);
    startProgram();
    write("one\n");
    findAll("one");
    QTRY_COMPARE(panel()->height(), height);
}

void TestSearchResults::thePanelComesLoose()
{
    write("one\n");
    findAll("one");
    panel()->looseButton()->click();
    QVERIFY(panel()->isWindow() && panel()->isVisible());
    run(Command::SearchResultsWindow);
    run(Command::NextResult);
    QCOMPARE(selected(), QString("one"));
    startProgram();
    write("one\n");
    findAll("one");
    QVERIFY(panel()->isFloating());
    panel()->looseButton()->click();
    QVERIFY(!panel()->isWindow());
}

QTEST_MAIN(TestSearchResults)
#include "test_search_results.moc"
