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

#pragma once

#include "documents/questions.h"
#include "marks/text_marks.h"
#include "search/find_settings.h"
#include "search/find_window.h"
#include "search/search_step.h"
#include "search/text_replace.h"
#include "search/text_search.h"
#include "search_results/find_in_files.h"
#include "search_results/replace_in_files.h"
#include "chrono/regional_formats/c_regional_formats.h"

#include <QElapsedTimer>
#include <QHash>
#include <QObject>
#include <QPointer>
#include <QTimer>

#include <functional>
#include <optional>
#include <utility>
#include <vector>

class QAction;
class QSettings;
class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// finder.h 1.0.139

// --- Version history ----------------------------------------------------
// v1.0.139: Localization is called Regional Formats
// v1.0.133: Uses the Chrono C++ library
// v0.2.109: The message for a wrong regular expression
// v0.2.107: Searches of a macro are recorded and played
// v0.2.94: Mark
// v0.2.92: Keeps the old version of a file
// v0.2.85: Find in Files for a folder
// v0.2.74: Replace in Files
// v0.2.73: Find in Files
// v0.2.72: The list of search results
// v0.2.69: Select and Find, and Find (Volatile)
// v0.1.66: Import and Export
// v0.1.57: Replacing without a question or without going on, expressions backward, and how much is remembered
// v0.1.50: Regular expressions
// v0.1.49: Replacing
// v0.1.45: Initial release

namespace chrono_text {

class Document;
class FindAll;
class SearchProgressWindow;
class ResultsPanel;
class DocumentTabs;
class MatchBackground;
class MatchCounter;
class Marker;
class TextStyler;

// Finding in the current tab: the commands Find..., Find Next and Find Previous, and what their window asks. The search
// goes on with the text and options of the last one, also after a restart.
class Finder : public QObject
{
    Q_OBJECT

public:
    // `showResult` shows a result while the window is closed; an empty one takes the last away. `keys` are the commands
    // that work in the window too. Without settings nothing is kept.
    Finder(DocumentTabs *tabs, TextStyler *styler, QSettings *settings, std::function<void(const QString &)> showResult,
           const QList<QAction *> &keys, QWidget *mainWindow);

    // Where Find All puts what it finds.
    void setResultsPanel(ResultsPanel *panel);

    void open(FindWindow::Tab tab = FindWindow::Tab::Find);
    // Opens Find in Files for this folder.
    void openIn(const QString &folder);
    // Asks before replacing in every tab; the tests answer themselves.
    void setAsker(Asker asker) { m_asker = std::move(asker); }
    void findNext() { find(false); }
    void findPrevious() { find(true); }
    // Looks for the selected text or the word at the caret, as a plain text; without one nothing happens. It becomes the
    // text of Find, which goes on with its other options;
    void selectAndFind(bool isBackward);
    // or Find keeps its own text and options.
    void findVolatile(bool isBackward);

    // The window; null until it is first opened.
    FindWindow *window() const { return m_window; }
    const FindSettings &settings() const { return m_findSettings; }
    void setSettings(const FindSettings &settings);
    // They count for good: what the lists no longer show is forgotten.
    void keepSettings();
    // Puts other choices of the window in use, but not its texts; nothing is kept.
    void showChoices(const SearchOptions &options, const WindowTransparency &transparency);
    const SearchOptions &options() const { return m_ownOptions ? *m_ownOptions : m_options; }
    WindowTransparency transparency() const;
    // How the numbers it shows are written.
    void setRegionalFormats(const CRegionalFormats &regionalFormats);
    // How Find in Files recognizes encodings.
    void setDecodeRules(const DecodeRules &rules) { m_decodeRules = rules; }
    // The colors of the theme.
    void setMarkColors(std::function<text_marks::Palette()> colors) { m_markColors = std::move(colors); }
    // What Replace in Files does with the old version of a file.
    void setOldVersionRules(const OldVersionRules &rules) { m_oldVersion = rules; }

    // While a macro runs, the same question is asked only once.
    void startRun();
    static QString wrongExpressionMessage();
    void endRun();
    // Does a search of a macro and waits until it is ready. What the window shows and remembers stays as it is. `isStopped` is asked meanwhile; false
    // when the user stopped it.
    bool play(const SearchStep &step, const std::function<bool()> &isStopped);

signals:
    // The user started this search or replacement.
    void used(const SearchStep &step);

private:
    ScintillaEditBase *area() const;
    bool isOpen() const;
    void makeWindow();
    void takeTextFrom(ScintillaEditBase *area);
    // `isNoted`: a macro that is recorded gets it.
    void find(bool isBackward, bool isNoted = true);
    void note(SearchStep::Action action);
    Answer ask(const Question &question);
    bool isSearching() const;
    void waitForEnd(const std::function<bool()> &isStopped);
    // Makes the search of `options` and tells its result.
    void search(const SearchOptions &options, bool isBackward);
    // The selection, or the word at the caret, which is selected; nothing when there is none.
    QString textHere() const;
    // The next match from the selection on, `isAround` when it came from the other side.
    // `mayBeEmptyHere` for a match of a regular expression that holds no text, right there.
    std::optional<text_search::Range> nextMatch(ScintillaEditBase *area, const text_search::Query &query, bool isBackward,
                                                bool mayBeEmptyHere, bool wrapsAround, bool &isAround) const;
    // Selects the match, or puts the caret at an empty one and says so.
    void showMatch(ScintillaEditBase *area, const text_search::Range &match);
    // Whether the caret still stands at the empty match that was found last.
    bool isAtEmptyMatch(ScintillaEditBase *area) const;
    // Whether a match without text right at the caret is a new one: not the one shown last, nor what was just put in.
    bool mayBeEmptyHere(ScintillaEditBase *area) const;
    // Tells what is wrong with a regular expression; false when it can be searched.
    bool refusesExpression(const text_search::Query &query);
    void count();
    void findAll(bool isInAllDocuments);
    void findInFiles();
    void replaceInFiles();
    void showReplacedInFiles(const ReplaceInFiles::Summary &summary);
    // Where the window says; nothing, with the reason in the bottom line, when that can't be searched. `name`: of the command.
    std::optional<FilesIn> filesWanted(const QString &name);
    void watch(FilesRun *run, const QString &name);
    void stopWatching();
    void showFoundInFiles(const FindInFiles::Summary &summary);
    void showFilesProgress();
    void followFolder();
    void showFoundAll(int hits, int files, int searched, bool tookTooLong);
    void markAll();
    void showMarked(qint64 matches);
    void clearMarks();
    void copyMarks();
    void stopSearching();  // Count, Find All and Mark All
    // What Count and Replace All work on.
    std::vector<text_search::Range> chosenRanges(ScintillaEditBase *area);
    void replace();
    void replaceAll();
    void replaceInAll();
    // Makes ready for a replace button; false when there is nothing to search for.
    bool startReplacing();
    bool refusesReplacement(const Document *document, const QByteArray &replacement);
    void tellRefusedReplacement(const Document *document);
    static text_replace::Outcome replaceAllIn(const Document *document, const SearchOptions &options, const text_search::Query &query,
                                              const std::vector<text_search::Range> &ranges);
    // Replaces in a whole tab and adds to `replaced`; or gives what is wrong, for the list of what was skipped. `name`: of the tab there.
    static QString replaceInTab(const Document *document, const QString &name, const SearchOptions &options, const text_search::Query &query, qint64 &replaced);
    void showMayReplace();
    QString number(qint64 value) const;
    void showCount(qint64 matches);
    // "12 matches in entire file", behind the name of the command.
    QString countText(const QString &command, qint64 matches) const;
    void showResult(ResultLine::Kind kind, const QString &message, const QString &reason = {});
    void clearResult();
    static QString reasonNothingFound(const SearchOptions &options);
    void followSelection();
    void showSelection();
    void showMatches();
    void remember();
    void rememberReplacement();
    void rememberFiles();

    DocumentTabs *m_tabs;
    TextStyler *m_styler;
    QSettings *m_settings;
    std::function<void(const QString &)> m_showResult;
    QList<QAction *> m_keys;
    QWidget *m_mainWindow;
    FindWindow *m_window = nullptr;
    MatchCounter *m_counter;
    Marker *m_marker;
    std::function<text_marks::Palette()> m_markColors;
    ResultsPanel *m_panel = nullptr;
    FindAll *m_findAll = nullptr;
    FindInFiles *m_findInFiles = nullptr;
    ReplaceInFiles *m_replaceInFiles = nullptr;
    FilesRun *m_run = nullptr;  // the one of these two that is busy
    QString m_runName;
    SearchProgressWindow *m_progress = nullptr;
    QTimer m_progressTimer;
    QElapsedTimer m_searchedFor;
    DecodeRules m_decodeRules;
    OldVersionRules m_oldVersion;
    MatchBackground *m_background;
    SearchOptions m_options;
    std::optional<SearchOptions> m_ownOptions;  // while m_options are those of a macro
    bool m_isRun = false;                       // a macro runs, with
    QHash<QString, Answer> m_answers;           // what was answered in it
    bool m_isRunStopped = false;
    std::optional<WindowTransparency> m_transparency;  // shown by showChoices(); else the kept one counts
    FindSettings m_findSettings;
    FindSettings m_keptSettings;
    Asker m_asker = askWithMessageBox;
    CRegionalFormats m_regionalFormats;
    enum class Counted { Selection, File, ToEnd, FromStart } m_counted = Counted::File;
    QPointer<ScintillaEditBase> m_followed;
    QPointer<ScintillaEditBase> m_emptyMatchArea;  // where an empty match was found last, and
    text_search::Position m_emptyMatch = 0;        // its place there
    QPointer<ScintillaEditBase> m_replacedArea;    // where Replace stayed at the text it put in, and
    text_search::Position m_replaced = 0;          // the place of the caret there
};

} // namespace chrono_text
