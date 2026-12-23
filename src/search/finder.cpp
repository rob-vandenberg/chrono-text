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

#include "search/finder.h"

#include "search/regular_expression.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "marks/marker.h"
#include "search/match_background.h"
#include "search/match_counter.h"
#include "search/wait_cursor.h"
#include "search_results/find_all.h"
#include "search_results/results_panel.h"
#include "sounds.h"
#include "chrono/look/window_place.h"
#include "chrono/dialog/c_window_blocker.h"
#include "chrono_library.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QFileInfo>
#include <QToolTip>

#include <QAction>
#include <QSettings>

#include <algorithm>

// --- Version ------------------------------------------------------------
// finder.cpp 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: Our own modal in place of Qt's
// v1.0.139: Localization is called Regional Formats
// v1.0.133: Uses the Chrono C++ library
// v0.2.125: A beep when nothing is found
// v0.2.109: The message for a wrong regular expression
// v0.2.107: Searches of a macro are recorded and played
// v0.2.94: Mark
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

namespace {

using text_search::Position;
using text_search::Range;

const QString historyKey = QStringLiteral("search/history");
const QString replacementHistoryKey = QStringLiteral("search/replacement-history");
const QString filterHistoryKey = QStringLiteral("search/filter-history");
const QString folderHistoryKey = QStringLiteral("search/folder-history");

// Whether the range holds at least so many characters, without counting more of a large one than needed.
bool hasCharacters(ScintillaEditBase *area, const Range &range, Position characters)
{
    constexpr Position mostBytes = 4;  // of one character
    const Position end = std::min(range.end, range.start + characters * mostBytes);
    return area->send(SCI_COUNTCHARACTERS, static_cast<Scintilla::uptr_t>(range.start), end) >= characters;
}

} // namespace

Finder::Finder(DocumentTabs *tabs, TextStyler *styler, QSettings *settings, std::function<void(const QString &)> showResult,
               const QList<QAction *> &keys, QWidget *mainWindow)
    : QObject(mainWindow)
    , m_tabs(tabs)
    , m_styler(styler)
    , m_settings(settings)
    , m_showResult(std::move(showResult))
    , m_keys(keys)
    , m_mainWindow(mainWindow)
    , m_counter(new MatchCounter(this))
    , m_marker(new Marker(this))
    , m_background(new MatchBackground(tabs, styler, this))
    , m_options(keptSearchOptions(settings))
    , m_findSettings(keptFindSettings(settings))
    , m_keptSettings(m_findSettings)
{
    m_options.mayGoBackWithExpression = m_findSettings.searchesExpressionsBackward;
    connect(m_counter, &MatchCounter::finished, this, &Finder::showCount);
    connect(m_counter, &MatchCounter::gaveUp, this, [this] {
        Finder::showResult(ResultLine::Kind::Problem, tr("Count: This regular expression takes too long. The search was stopped."));
    });
    connect(m_counter, &MatchCounter::interrupted, this, &Finder::clearResult);
    connect(m_marker, &Marker::finished, this, &Finder::showMarked);
    connect(m_marker, &Marker::gaveUp, this, [this] {
        Finder::showResult(ResultLine::Kind::Problem, tr("Mark: This regular expression takes too long. The search was stopped."));
    });
    connect(m_marker, &Marker::interrupted, this, &Finder::clearResult);
    connect(m_marker, &Marker::stopped, this, [this] { Finder::showResult(ResultLine::Kind::Information, tr("Mark: stopped")); });
    connect(m_tabs, &DocumentTabs::currentChanged, this, [this] {
        if (m_counter->isCounting() || m_marker->isMarking()) {
            m_counter->stop();
            m_marker->stop();
            clearResult();
        }
        followSelection();
        followFolder();
        showMayReplace();
    });
    connect(m_tabs, &DocumentTabs::documentChanged, this, &Finder::showMayReplace);
    connect(m_tabs, &DocumentTabs::documentChanged, this, &Finder::followFolder);
    connect(&m_progressTimer, &QTimer::timeout, this, &Finder::showFilesProgress);
}

ScintillaEditBase *Finder::area() const
{
    return m_tabs->current() == nullptr ? nullptr : m_tabs->current()->textArea();
}

bool Finder::isOpen() const
{
    return m_window != nullptr && m_window->isVisible();
}

void Finder::makeWindow()
{
    m_window = new FindWindow(m_options, transparency(), m_mainWindow);
    m_window->addActions(m_keys);
    m_window->setSettings(m_findSettings, m_keptSettings);
    if (m_settings != nullptr) {
        constexpr QSize first(760, 100);  // the height is its own
        new WindowPlace(m_window, *m_settings, QStringLiteral("search/place"), first);
        m_window->setHistory(m_settings->value(historyKey).toStringList());
        m_window->setReplacementHistory(m_settings->value(replacementHistoryKey).toStringList());
        m_window->setFilterHistory(m_settings->value(filterHistoryKey).toStringList());
        m_window->setFolderHistory(m_settings->value(folderHistoryKey).toStringList());
    }
    connect(m_window, &FindWindow::optionsChanged, this, [this] {
        SearchOptions &own = m_ownOptions ? *m_ownOptions : m_options;
        own = m_window->options();
        if (m_settings != nullptr)
            keepSearchOptions(*m_settings, own);
        showMatches();
    });
    connect(m_window, &FindWindow::transparencyChanged, this, [this] {
        if (m_settings != nullptr)
            keepTransparency(*m_settings, m_window->transparency());
    });
    connect(m_window, &FindWindow::textCutOff, this, [this](int kept) {
        m_window->result()->show(ResultLine::Kind::Problem,
                                 tr("The text is too long: only the first %1 characters were kept.").arg(number(kept)));
    });
    connect(m_window, &FindWindow::findAsked, this, [this](bool isBackward) { find(isBackward); });
    connect(m_window, &FindWindow::countAsked, this, &Finder::count);
    connect(m_window, &FindWindow::findAllAsked, this, &Finder::findAll);
    connect(m_window, &FindWindow::markAllAsked, this, &Finder::markAll);
    connect(m_window, &FindWindow::clearMarksAsked, this, &Finder::clearMarks);
    connect(m_window, &FindWindow::copyMarksAsked, this, &Finder::copyMarks);
    connect(m_window, &FindWindow::findInFilesAsked, this, &Finder::findInFiles);
    connect(m_window, &FindWindow::replaceInFilesAsked, this, &Finder::replaceInFiles);
    connect(m_window, &FindWindow::replaceAsked, this, &Finder::replace);
    connect(m_window, &FindWindow::replaceAllAsked, this, &Finder::replaceAll);
    connect(m_window, &FindWindow::replaceInAllAsked, this, &Finder::replaceInAll);
    connect(m_window, &FindWindow::closed, this, [this] {
        stopSearching();
        clearResult();
        followSelection();
        showMatches();
        m_mainWindow->activateWindow();
        if (area() != nullptr)
            area()->setFocus();
    });
}

void Finder::open(FindWindow::Tab tab)
{
    if (m_window == nullptr)
        makeWindow();
    const bool isInUse = isOpen() && m_window->isActiveWindow();
    followFolder();
    if (Document *document = m_tabs->current(); !isInUse && document != nullptr && !document->isNew()
        && (m_findSettings.startsInCurrentFolder || m_options.folder.isEmpty()))
        m_window->setFolder(QFileInfo(document->path()).absolutePath());
    if (!isInUse && area() != nullptr) {
        // Pressed in the text: the search starts with what stands there. Pressed in the window, its text stays.
        clearResult();
        takeTextFrom(area());
        m_window->searchInSelection(text_search::hasSelection(area())
                                    && hasCharacters(area(), text_search::selection(area()), m_findSettings.selectionToSearchIn));
    }
    m_window->showTab(tab);
    showMayReplace();
    m_window->show();
    m_window->raise();
    m_window->activateWindow();
    m_window->startTyping();
    followSelection();
    showMatches();
}

void Finder::openIn(const QString &folder)
{
    open(FindWindow::Tab::Files);
    m_window->setFolder(folder);
}

void Finder::takeTextFrom(ScintillaEditBase *area)
{
    Range range = text_search::selection(area);
    if (text_search::hasSelection(area)) {
        if (!m_findSettings.startsWithSelection)
            return;
    } else {
        if (!m_findSettings.startsWithWord)
            return;
        const auto caret = static_cast<Scintilla::uptr_t>(range.start);
        range = {area->send(SCI_WORDSTARTPOSITION, caret, 1), area->send(SCI_WORDENDPOSITION, caret, 1)};
    }
    if (range.start < range.end && !hasCharacters(area, range, Position(m_findSettings.longestStart) + 1))
        m_window->setText(text_search::textOf(area, range));
}

void Finder::setSettings(const FindSettings &settings)
{
    if (settings == m_findSettings)
        return;
    m_findSettings = settings;
    if (m_panel != nullptr)
        m_panel->setOneHitPerRow(settings.hasOneResultPerRow);
    m_options.mayGoBackWithExpression = m_findSettings.searchesExpressionsBackward;
    if (m_window != nullptr)
        m_window->setSettings(m_findSettings, m_keptSettings);
    showMatches();
}

WindowTransparency Finder::transparency() const
{
    return m_window != nullptr ? m_window->transparency() : m_transparency.value_or(keptTransparency(m_settings));
}

void Finder::showChoices(const SearchOptions &options, const WindowTransparency &transparency)
{
    SearchOptions shown = options;
    shown.text = m_options.text;
    shown.replacement = m_options.replacement;
    shown.filters = m_options.filters;
    shown.folder = m_options.folder;
    shown.isInSelection = m_options.isInSelection;
    shown.mayGoBackWithExpression = m_options.mayGoBackWithExpression;
    m_options = shown;
    m_transparency = transparency;
    if (m_window != nullptr) {
        const QSignalBlocker quiet(m_window);  // its changes are kept at once, these are not
        m_window->showChoices(options, transparency);
    }
    showMatches();
}

void Finder::keepSettings()
{
    m_keptSettings = m_findSettings;
    if (m_window != nullptr)
        m_window->setSettings(m_findSettings, m_keptSettings);
    if (m_settings == nullptr)
        return;
    for (const auto &[key, most] : {std::pair(historyKey, m_keptSettings.rememberedTexts), std::pair(replacementHistoryKey, m_keptSettings.rememberedReplacements),
                                    std::pair(filterHistoryKey, m_keptSettings.rememberedFilters), std::pair(folderHistoryKey, m_keptSettings.rememberedFolders)})
        m_settings->setValue(key, m_settings->value(key).toStringList().mid(0, most));
}

void Finder::find(bool isBackward, bool isNoted)
{
    ScintillaEditBase *text = area();
    if (text == nullptr)
        return;
    if (m_options.text.isEmpty()) {
        open();
        return;
    }
    if (isBackward && m_options.mode == SearchMode::RegularExpression && !m_findSettings.searchesExpressionsBackward) {
        ask({.kind = Question::Kind::Information,
             .title = tr("Find Previous"),
             .text = tr("Searching backward isn't possible with a regular expression, because the results could be wrong.")});
        return;
    }
    remember();
    if (isNoted)
        note(isBackward ? SearchStep::Action::FindPrevious : SearchStep::Action::FindNext);
    search(m_options, isBackward);
}

QString Finder::textHere() const
{
    ScintillaEditBase *text = area();
    if (text == nullptr)
        return {};
    Range range = text_search::selection(text);
    if (!text_search::hasSelection(text)) {
        const auto caret = static_cast<Scintilla::uptr_t>(range.start);
        range = {text->send(SCI_WORDSTARTPOSITION, caret, 1), text->send(SCI_WORDENDPOSITION, caret, 1)};
        // Selected, so that the search goes on behind or before it and doesn't find this word first.
        if (range.start < range.end)
            text_search::select(text, range);
    }
    return range.start < range.end ? text_search::textOf(text, range) : QString();
}

void Finder::selectAndFind(bool isBackward)
{
    const QString text = textHere();
    if (text.isEmpty())
        return;
    if (m_window == nullptr)
        makeWindow();  // it holds the text, its history and the options
    m_window->setPlainText(text);
    find(isBackward, false);  // a macro gets the command
}

void Finder::findVolatile(bool isBackward)
{
    const QString text = textHere();
    if (text.isEmpty())
        return;
    SearchOptions options;
    options.text = text;
    search(options, isBackward);
}

void Finder::search(const SearchOptions &options, bool isBackward)
{
    ScintillaEditBase *text = area();
    stopSearching();
    clearResult();
    const text_search::Query query = text_search::queryFor(options);
    if (refusesExpression(query))
        return;
    bool isAround = false;
    std::optional<Range> match;
    try {
        constexpr Position largeFile = 10'000'000;
        const WaitCursor cursor(text->send(SCI_GETLENGTH) > largeFile || query.expression != nullptr);
        match = nextMatch(text, query, isBackward, mayBeEmptyHere(text), options.wrapsAround, isAround);
    } catch (const text_search::TakesTooLong &) {
        showResult(ResultLine::Kind::Problem, tr("Find: This regular expression takes too long. The search was stopped."));
        return;
    }
    if (!match) {
        showResult(ResultLine::Kind::Problem, tr("Find: Can't find the text \"%1\"").arg(options.text), reasonNothingFound(options));
        sounds::beep();
        return;
    }
    showMatch(text, *match);
    if (isAround) {
        showResult(ResultLine::Kind::Wrapped, isBackward ? tr("Find: Reached document beginning, first occurrence from the bottom found.")
                                                         : tr("Find: Reached document end, first occurrence from the top found."));
    }
}

void Finder::showMatch(ScintillaEditBase *text, const Range &match)
{
    text_search::select(text, match);
    if (match.start < match.end)
        return;
    m_emptyMatchArea = text;
    m_emptyMatch = match.start;
    const QPoint caret(static_cast<int>(text->send(SCI_POINTXFROMPOSITION, 0, match.start)),
                       static_cast<int>(text->send(SCI_POINTYFROMPOSITION, 0, match.start) + text->send(SCI_TEXTHEIGHT)));
    constexpr int shown = 3000;  // milliseconds
    QToolTip::showText(text->viewport()->mapToGlobal(caret), tr("zero length match"), text, {}, shown);
}

bool Finder::isAtEmptyMatch(ScintillaEditBase *text) const
{
    return m_emptyMatchArea == text && !text_search::hasSelection(text) && text_search::selection(text).start == m_emptyMatch;
}

bool Finder::mayBeEmptyHere(ScintillaEditBase *text) const
{
    const bool isBehindReplaced = m_replacedArea == text && text_search::selection(text).start == m_replaced;
    return !text_search::hasSelection(text) && !isAtEmptyMatch(text) && !isBehindReplaced;
}

bool Finder::refusesExpression(const text_search::Query &query)
{
    if (query.expression == nullptr || query.expression->isValid())
        return false;
    showResult(ResultLine::Kind::Problem, wrongExpressionMessage(), query.expression->error());
    return true;
}

QString Finder::wrongExpressionMessage()
{
    return tr("Find: Invalid regular expression");
}

std::optional<Range> Finder::nextMatch(ScintillaEditBase *text, const text_search::Query &query, bool isBackward, bool mayBeEmptyHere,
                                       bool wrapsAround, bool &isAround) const
{
    const Position length = text->send(SCI_GETLENGTH);
    const Range selected = text_search::selection(text);
    const text_search::Manner manner{.mayBeEmptyAtStart = mayBeEmptyHere, .until = text_search::patienceFor(length)};
    if (isBackward && query.expression != nullptr) {
        const auto before = text_search::lastMatch(text, *query.expression, selected.start, mayBeEmptyHere, *manner.until);
        isAround = !before && wrapsAround;
        return isAround ? text_search::lastMatch(text, *query.expression, length, true, *manner.until) : before;
    }
    std::optional<Range> match =
        isBackward ? text_search::find(text, query, selected.start, 0) : text_search::find(text, query, selected.end, length, manner);
    isAround = !match && wrapsAround;
    if (isAround && query.expression != nullptr) {
        // Nothing starts behind the selection any more: the first one of the whole text is the next.
        match = text_search::find(text, query, 0, length, {.until = manner.until});
    } else if (isAround) {
        // From the other side, up to where it started; a match can lie across that place.
        match = isBackward ? text_search::find(text, query, length, std::max<Position>(selected.start - query.longestMatch(), 0))
                           : text_search::find(text, query, 0, std::min(selected.end + query.longestMatch(), length));
    }
    return match;
}

QString Finder::reasonNothingFound(const SearchOptions &options)
{
    QStringList reasons;
    if (options.matchesCase)
        reasons += tr("Match case is on.");
    if (options.searchesWholeWords())
        reasons += tr("Match whole word only is on.");
    if (!options.wrapsAround)
        reasons += tr("Wrap around is off.");
    if (reasons.isEmpty())
        return {};
    return tr("This may be the reason:") + QLatin1Char('\n') + reasons.join(QLatin1Char('\n'));
}

void Finder::count()
{
    ScintillaEditBase *text = area();
    if (text == nullptr)
        return;
    if (m_options.text.isEmpty()) {
        m_window->startTyping();
        return;
    }
    remember();
    stopSearching();
    clearResult();
    const text_search::Query query = text_search::queryFor(m_options);
    if (refusesExpression(query))
        return;
    note(SearchStep::Action::Count);
    m_counter->start(text, query, chosenRanges(text));
    if (m_counter->isCounting())
        showResult(ResultLine::Kind::Information, tr("Count: counting..."));
}

void Finder::setResultsPanel(ResultsPanel *panel)
{
    m_panel = panel;
    m_panel->setOneHitPerRow(m_findSettings.hasOneResultPerRow);
    m_panel->setRegionalFormats(m_regionalFormats);
    m_findAll = new FindAll(panel, this);
    connect(m_findAll, &FindAll::finished, this, &Finder::showFoundAll);
    m_findInFiles = new FindInFiles(panel, m_tabs, this);
    connect(m_findInFiles, &FindInFiles::finished, this, &Finder::showFoundInFiles);
    m_replaceInFiles = new ReplaceInFiles(m_tabs, this);
    connect(m_replaceInFiles, &ReplaceInFiles::finished, this, &Finder::showReplacedInFiles);
}

void Finder::setRegionalFormats(const CRegionalFormats &regionalFormats)
{
    m_regionalFormats = regionalFormats;
    if (m_panel != nullptr)
        m_panel->setRegionalFormats(regionalFormats);
}

void Finder::stopSearching()
{
    m_counter->stop();
    m_marker->stop();
    if (m_findAll != nullptr)
        m_findAll->stop();
}

void Finder::findAll(bool isInAllDocuments)
{
    ScintillaEditBase *text = area();
    if (text == nullptr || m_findAll == nullptr)
        return;
    if (m_options.text.isEmpty()) {
        m_window->startTyping();
        return;
    }
    remember();
    stopSearching();
    clearResult();
    const text_search::Query query = text_search::queryFor(m_options);
    if (refusesExpression(query))
        return;
    note(isInAllDocuments ? SearchStep::Action::FindAllInAll : SearchStep::Action::FindAll);
    const bool isInSelection = !isInAllDocuments && m_options.isInSelection && text_search::hasSelection(text);
    m_findAll->start(m_options, query, isInAllDocuments ? m_tabs->documents() : std::vector<Document *>{m_tabs->current()},
                     isInSelection ? text_search::selections(text) : std::vector<Range>());
    if (m_findAll->isSearching())
        showResult(ResultLine::Kind::Information, tr("Find All: searching..."));
}

void Finder::showFoundAll(int hits, int files, int searched, bool tookTooLong)
{
    const bool staysOpen = hits == 0 || tookTooLong || m_findSettings.staysOpenAfterFindAll;
    if (!staysOpen && isOpen())
        CWindowBlocker::close(m_window);  // also while a dialog is open
    m_panel->open();
    if (!staysOpen)
        return;
    if (isOpen())
        m_window->activateWindow();
    if (tookTooLong) {
        showResult(ResultLine::Kind::Problem, tr("Find All: This regular expression takes too long. The search was stopped."));
        return;
    }
    showResult(hits == 0 ? ResultLine::Kind::Problem : ResultLine::Kind::Information,
               tr("Find All: %1").arg(ResultList::summary(hits, files, searched, m_regionalFormats)), hits == 0 ? reasonNothingFound(m_options) : QString());
}

std::vector<Range> Finder::chosenRanges(ScintillaEditBase *text)
{
    const Position length = text->send(SCI_GETLENGTH);
    const Range selected = text_search::selection(text);
    if (m_options.isInSelection && text_search::hasSelection(text)) {
        m_counted = Counted::Selection;
        return text_search::selections(text);
    }
    if (m_options.wrapsAround) {
        m_counted = Counted::File;
        return {{0, length}};
    }
    // A selected match, such as Find Next leaves, belongs to it.
    if (m_options.searchesBackward()) {
        m_counted = Counted::FromStart;
        return {{0, selected.end}};
    }
    m_counted = Counted::ToEnd;
    return {{selected.start, length}};
}

QString Finder::number(qint64 value) const
{
    return m_regionalFormats.number(static_cast<double>(value), 0);
}

void Finder::showCount(qint64 matches)
{
    showResult(ResultLine::Kind::Information, countText(tr("Count: %1"), matches));
}

QString Finder::countText(const QString &command, qint64 matches) const
{
    const bool isOne = matches == 1;
    QString text;
    switch (m_counted) {
    case Counted::Selection:
        text = isOne ? tr("1 match in selected text") : tr("%1 matches in selected text").arg(number(matches));
        break;
    case Counted::File:
        text = isOne ? tr("1 match in entire file") : tr("%1 matches in entire file").arg(number(matches));
        break;
    case Counted::ToEnd:
        text = isOne ? tr("1 match from caret to end-of-file") : tr("%1 matches from caret to end-of-file").arg(number(matches));
        break;
    case Counted::FromStart:
        text = isOne ? tr("1 match from start-of-file to caret") : tr("%1 matches from start-of-file to caret").arg(number(matches));
        break;
    }
    return command.arg(text);
}

void Finder::showResult(ResultLine::Kind kind, const QString &message, const QString &reason)
{
    if (isOpen())
        m_window->result()->show(kind, message, reason);
    else
        m_showResult(message);
}

void Finder::clearResult()
{
    if (m_window != nullptr)
        m_window->result()->clearMessage();
    m_showResult(QString());
}

void Finder::followSelection()
{
    ScintillaEditBase *wanted = isOpen() ? area() : nullptr;
    if (m_followed != wanted) {
        if (m_followed != nullptr)
            disconnect(m_followed, nullptr, this, nullptr);
        m_followed = wanted;
        if (m_followed != nullptr)
            connect(m_followed, &ScintillaEditBase::updateUi, this, &Finder::showSelection);
    }
    showSelection();
}

void Finder::showSelection()
{
    if (m_window != nullptr && m_followed != nullptr)
        m_window->setHasSelection(text_search::hasSelection(m_followed));
}

void Finder::showMatches()
{
    m_background->show(isOpen() && m_findSettings.showsAllMatches ? text_search::queryFor(options()) : text_search::Query());
}

void Finder::remember()
{
    if (m_window == nullptr || m_ownOptions)
        return;
    m_window->remember();
    if (m_settings != nullptr)
        m_settings->setValue(historyKey, m_window->history());
}

void Finder::rememberFiles()
{
    if (m_ownOptions)
        return;
    m_window->rememberFiles();
    if (m_settings == nullptr)
        return;
    m_settings->setValue(filterHistoryKey, m_window->filterHistory());
    m_settings->setValue(folderHistoryKey, m_window->folderHistory());
}

void Finder::rememberReplacement()
{
    if (m_ownOptions)
        return;
    remember();
    m_window->rememberReplacement();
    if (m_settings != nullptr)
        m_settings->setValue(replacementHistoryKey, m_window->replacementHistory());
}

} // namespace chrono_text
