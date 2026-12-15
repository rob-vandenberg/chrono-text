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

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "search/match_background.h"
#include "search/match_counter.h"
#include "search/wait_cursor.h"
#include "window_place.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QSettings>

#include <algorithm>

// --- Version ------------------------------------------------------------
// finder.cpp 0.1.49

// --- Version history ----------------------------------------------------
// v0.1.49: Replacing
// v0.1.45: Initial release

namespace chrono_text {

namespace {

using text_search::Position;
using text_search::Range;

const QString historyKey = QStringLiteral("search/history");
const QString replacementHistoryKey = QStringLiteral("search/replacement-history");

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
    , m_background(new MatchBackground(tabs, styler, this))
    , m_options(keptSearchOptions(settings))
    , m_findSettings(keptFindSettings(settings))
{
    connect(m_counter, &MatchCounter::finished, this, &Finder::showCount);
    connect(m_counter, &MatchCounter::interrupted, this, &Finder::clearResult);
    connect(m_tabs, &DocumentTabs::currentChanged, this, [this] {
        if (m_counter->isCounting()) {
            m_counter->stop();
            clearResult();
        }
        followSelection();
        showMayReplace();
    });
    connect(m_tabs, &DocumentTabs::documentChanged, this, &Finder::showMayReplace);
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
    m_window = new FindWindow(m_options, keptTransparency(m_settings), m_mainWindow);
    m_window->addActions(m_keys);
    m_window->setMonospaced(m_findSettings.isMonospaced);
    if (m_settings != nullptr) {
        constexpr QSize first(760, 100);  // the height is its own
        new WindowPlace(m_window, *m_settings, QStringLiteral("search/place"), first);
        m_window->setHistory(m_settings->value(historyKey).toStringList());
        m_window->setReplacementHistory(m_settings->value(replacementHistoryKey).toStringList());
    }
    connect(m_window, &FindWindow::optionsChanged, this, [this] {
        m_options = m_window->options();
        if (m_settings != nullptr)
            keepSearchOptions(*m_settings, m_options);
        showMatches();
    });
    connect(m_window, &FindWindow::transparencyChanged, this, [this] {
        if (m_settings != nullptr)
            keepTransparency(*m_settings, m_window->transparency());
    });
    connect(m_window, &FindWindow::findAsked, this, &Finder::find);
    connect(m_window, &FindWindow::countAsked, this, &Finder::count);
    connect(m_window, &FindWindow::replaceAsked, this, &Finder::replace);
    connect(m_window, &FindWindow::replaceAllAsked, this, &Finder::replaceAll);
    connect(m_window, &FindWindow::replaceInAllAsked, this, &Finder::replaceInAll);
    connect(m_window, &FindWindow::closed, this, [this] {
        m_counter->stop();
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
    if (!isInUse && area() != nullptr) {
        // Pressed in the text: the search starts with what stands there. Pressed in the window, its text stays.
        takeTextFrom(area());
        m_window->searchInSelection(text_search::hasSelection(area())
                                    && hasCharacters(area(), text_search::selection(area()), m_findSettings.selectionToSearchIn));
        clearResult();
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
    if (m_window != nullptr)
        m_window->setMonospaced(m_findSettings.isMonospaced);
    showMatches();
}

void Finder::find(bool isBackward)
{
    ScintillaEditBase *text = area();
    if (text == nullptr)
        return;
    if (m_options.text.isEmpty()) {
        open();
        return;
    }
    m_counter->stop();
    clearResult();
    remember();
    constexpr Position largeFile = 10'000'000;
    const WaitCursor cursor(text->send(SCI_GETLENGTH) > largeFile);
    bool isAround = false;
    const std::optional<Range> match = nextMatch(text, isBackward, isAround);
    if (!match) {
        showResult(ResultLine::Kind::Problem, tr("Find: Can't find the text \"%1\"").arg(m_options.text), reasonNothingFound());
        return;
    }
    text_search::select(text, *match);
    if (isAround) {
        showResult(ResultLine::Kind::Wrapped, isBackward ? tr("Find: Reached document beginning, first occurrence from the bottom found.")
                                                         : tr("Find: Reached document end, first occurrence from the top found."));
    }
}

std::optional<Range> Finder::nextMatch(ScintillaEditBase *text, bool isBackward, bool &isAround) const
{
    const Position length = text->send(SCI_GETLENGTH);
    const text_search::Query query = text_search::queryFor(m_options);
    const Range selected = text_search::selection(text);
    std::optional<Range> match =
        isBackward ? text_search::find(text, query, selected.start, 0) : text_search::find(text, query, selected.end, length);
    isAround = !match && m_options.wrapsAround;
    if (isAround) {
        // From the other side, up to where it started; a match can lie across that place.
        match = isBackward ? text_search::find(text, query, length, std::max<Position>(selected.start - query.longestMatch(), 0))
                           : text_search::find(text, query, 0, std::min(selected.end + query.longestMatch(), length));
    }
    return match;
}

QString Finder::reasonNothingFound() const
{
    QStringList reasons;
    if (m_options.matchesCase)
        reasons += tr("Match case is on.");
    if (m_options.isWholeWord)
        reasons += tr("Match whole word only is on.");
    if (!m_options.wrapsAround)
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
    std::vector<Range> ranges = chosenRanges(text);
    clearResult();
    m_counter->start(text, text_search::queryFor(m_options), std::move(ranges));
    if (m_counter->isCounting())
        showResult(ResultLine::Kind::Information, tr("Count: counting..."));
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
    if (m_options.isBackward) {
        m_counted = Counted::FromStart;
        return {{0, selected.start}};
    }
    m_counted = Counted::ToEnd;
    return {{selected.end, length}};
}

QString Finder::number(qint64 value) const
{
    return m_localization.number(static_cast<double>(value), 0);
}

void Finder::showCount(qint64 matches)
{
    const bool isOne = matches == 1;
    QString message;
    switch (m_counted) {
    case Counted::Selection:
        message = isOne ? tr("Count: 1 match in selected text") : tr("Count: %1 matches in selected text").arg(number(matches));
        break;
    case Counted::File:
        message = isOne ? tr("Count: 1 match in entire file") : tr("Count: %1 matches in entire file").arg(number(matches));
        break;
    case Counted::ToEnd:
        message = isOne ? tr("Count: 1 match from caret to end-of-file") : tr("Count: %1 matches from caret to end-of-file").arg(number(matches));
        break;
    case Counted::FromStart:
        message = isOne ? tr("Count: 1 match from start-of-file to caret") : tr("Count: %1 matches from start-of-file to caret").arg(number(matches));
        break;
    }
    showResult(ResultLine::Kind::Information, message);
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
    m_background->show(isOpen() && m_findSettings.showsAllMatches ? text_search::queryFor(m_options) : text_search::Query());
}

void Finder::remember()
{
    if (m_window == nullptr)
        return;
    m_window->remember();
    if (m_settings != nullptr)
        m_settings->setValue(historyKey, m_window->history());
}

void Finder::rememberReplacement()
{
    remember();
    m_window->rememberReplacement();
    if (m_settings != nullptr)
        m_settings->setValue(replacementHistoryKey, m_window->replacementHistory());
}

} // namespace chrono_text
