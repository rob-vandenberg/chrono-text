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

#include "search/incremental_search.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "search/match_background.h"
#include "search/match_counter.h"
#include "search/search_options.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QSettings>
#include <QVBoxLayout>

#include <algorithm>

// --- Version ------------------------------------------------------------
// incremental_search.cpp 1.0.139

// --- Version history ----------------------------------------------------
// v1.0.139: Localization is called Regional Formats
// v0.2.69: Initial release

namespace chrono_text {

namespace {

using text_search::Position;
using text_search::Range;

const QString topKey = QStringLiteral("search/incremental-at-top");
constexpr Position longestStart = 1024;  // bytes: a longer selection isn't taken over

} // namespace

IncrementalSearch::IncrementalSearch(DocumentTabs *tabs, TextStyler *styler, QSettings *settings, QVBoxLayout *column, QAction *next, QAction *previous,
                                     QObject *parent)
    : QObject(parent)
    , m_tabs(tabs)
    , m_settings(settings)
    , m_column(column)
    , m_bar(new IncrementalBar(next, previous))
    , m_counter(new MatchCounter(this))
    , m_background(new MatchBackground(tabs, styler, this, MatchBackground::incrementalIndicator))
    , m_isAtTop(settings != nullptr && settings->value(topKey).toBool())
{
    m_bar->hide();
    m_bar->setOptions(keptIncrementalOptions(settings));
    place();
    connect(m_bar, &IncrementalBar::textEdited, this, &IncrementalSearch::searchWhatIsTyped);
    connect(m_bar, &IncrementalBar::searchAsked, this, &IncrementalSearch::searchNext);
    connect(m_bar, &IncrementalBar::closeAsked, this, &IncrementalSearch::close);
    connect(m_bar, &IncrementalBar::optionsChanged, this, [this] {
        if (m_settings != nullptr)
            keepIncrementalOptions(*m_settings, m_bar->options());
        if (m_bar->isVisible())
            searchWhatIsTyped();
    });
    connect(m_bar, &IncrementalBar::moveAsked, this, [this] {
        m_isAtTop = !m_isAtTop;
        if (m_settings != nullptr)
            m_settings->setValue(topKey, m_isAtTop);
        const bool wasTyping = m_bar->isTyping();
        place();
        if (wasTyping)
            m_bar->startTyping();
    });
    connect(m_counter, &MatchCounter::finished, this, &IncrementalSearch::showCount);
    connect(m_tabs, &DocumentTabs::currentChanged, this, [this] {
        clearResult();
        follow();
    });
}

ScintillaEditBase *IncrementalSearch::area() const
{
    return m_tabs->current() == nullptr ? nullptr : m_tabs->current()->textArea();
}

void IncrementalSearch::place()
{
    m_column->removeWidget(m_bar);
    m_column->insertWidget(m_isAtTop ? 0 : -1, m_bar);
    m_bar->setIsAtTop(m_isAtTop);
}

text_search::Query IncrementalSearch::query() const
{
    SearchOptions options;
    options.text = m_bar->text();
    options.matchesCase = m_bar->options().matchesCase;
    return text_search::queryFor(options);
}

void IncrementalSearch::use()
{
    if (m_bar->isVisible()) {
        if (m_bar->isTyping())
            searchNext(false);
        else
            m_bar->startTyping();
        return;
    }
    if (ScintillaEditBase *text = area(); text != nullptr && text_search::hasSelection(text)) {
        const Range selected = text_search::selection(text);
        const bool isOneLine = text->send(SCI_LINEFROMPOSITION, static_cast<Scintilla::uptr_t>(selected.start))
                               == text->send(SCI_LINEFROMPOSITION, static_cast<Scintilla::uptr_t>(selected.end));
        if (selected.start < selected.end && isOneLine && selected.end - selected.start <= longestStart)
            m_bar->setText(text_search::textOf(text, selected));
    }
    m_bar->show();
    m_bar->startTyping();
    follow();
    showMatches();
}

void IncrementalSearch::close()
{
    m_bar->hide();
    clearResult();
    follow();
    showMatches();
    if (area() != nullptr)
        area()->setFocus();
}

void IncrementalSearch::follow()
{
    ScintillaEditBase *wanted = m_bar->isVisible() ? area() : nullptr;
    if (m_followed == wanted)
        return;
    if (m_followed != nullptr)
        disconnect(m_followed, nullptr, this, nullptr);
    m_followed = wanted;
    if (m_followed == nullptr)
        return;
    // In a changed text the number of the match is another one.
    connect(m_followed, &ScintillaEditBase::modified, this, [this](Scintilla::ModificationFlags type) {
        if (Scintilla::FlagSet(type, Scintilla::ModificationFlags::InsertText | Scintilla::ModificationFlags::DeleteText))
            clearResult();
    });
}

void IncrementalSearch::searchWhatIsTyped()
{
    clearResult();
    showMatches();
    ScintillaEditBase *text = area();
    const text_search::Query wanted = query();
    if (text == nullptr || wanted.isEmpty())
        return;
    const Position length = text->send(SCI_GETLENGTH);
    const Position start = text_search::selection(text).start;
    std::optional<Range> match = text_search::find(text, wanted, start, length);
    if (match) {
        show(match, {});
        return;
    }
    match = text_search::find(text, wanted, 0, std::min(start + wanted.longestMatch(), length));
    show(match, tr("Reached end of text, continued from the top"));
}

void IncrementalSearch::searchNext(bool isBackward)
{
    clearResult();
    showMatches();
    ScintillaEditBase *text = area();
    const text_search::Query wanted = query();
    if (text == nullptr || wanted.isEmpty())
        return;
    const Position length = text->send(SCI_GETLENGTH);
    const Range selected = text_search::selection(text);
    std::optional<Range> match = isBackward ? text_search::find(text, wanted, selected.start, 0) : text_search::find(text, wanted, selected.end, length);
    if (match) {
        show(match, {});
        return;
    }
    // From the other side; a match can lie across the place where it started.
    match = isBackward ? text_search::find(text, wanted, length, std::max<Position>(selected.start - wanted.longestMatch(), 0))
                       : text_search::find(text, wanted, 0, std::min(selected.end + wanted.longestMatch(), length));
    show(match, isBackward ? tr("Reached top of text, continued from the end") : tr("Reached end of text, continued from the top"));
}

void IncrementalSearch::show(const std::optional<Range> &match, const QString &around)
{
    if (!match) {
        m_bar->showResult(ResultLine::Kind::Problem, tr("Phrase not found"));
        return;
    }
    text_search::select(area(), *match);
    m_around = around;
    m_bar->showResult(ResultLine::Kind::Wrapped, m_around);
    if (m_bar->options().counts)
        startCounting();
}

void IncrementalSearch::startCounting()
{
    // First up to the match, then the rest.
    m_upToMatch = -1;
    m_counter->start(area(), query(), {{0, text_search::selection(area()).end}});
}

void IncrementalSearch::showCount(qint64 matches)
{
    if (m_upToMatch < 0) {
        m_upToMatch = matches;
        m_counter->start(area(), query(), {{text_search::selection(area()).end, area()->send(SCI_GETLENGTH)}});
        return;
    }
    const auto number = [this](qint64 value) { return m_regionalFormats.number(static_cast<double>(value), 0); };
    const QString count = QStringLiteral("%1/%2").arg(number(m_upToMatch), number(m_upToMatch + matches));
    if (m_around.isEmpty())
        m_bar->showResult(ResultLine::Kind::Information, count);
    else
        m_bar->showResult(ResultLine::Kind::Wrapped, count + QStringLiteral(" - ") + m_around);
}

void IncrementalSearch::showMatches()
{
    m_background->show(m_bar->isVisible() && m_bar->options().highlightsAll ? query() : text_search::Query());
}

void IncrementalSearch::clearResult()
{
    m_counter->stop();
    m_bar->showResult(ResultLine::Kind::Information, {});
}

} // namespace chrono_text
