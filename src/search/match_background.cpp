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

#include "search/match_background.h"

#include "search/regular_expression.h"
#include "search/text_in_view.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "editor_themes/part_colors.h"
#include "documents/text_styler.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QEvent>

#include <algorithm>
#include <cstdlib>
#include <optional>

// --- Version ------------------------------------------------------------
// match_background.cpp 1.2.160

// --- Version history ----------------------------------------------------
// v1.2.160: Files with clear names and places
// v0.2.101: No color when the theme has it switched off
// v0.2.98: What a theme gives no color has that of normal text
// v0.2.83: The area of tabs that is not in use
// v0.2.71: The same word elsewhere, matching tags and links
// v0.2.69: The bar of Incremental Search has its own
// v0.1.50: Regular expressions
// v0.1.45: Initial release

namespace chrono_text {

namespace {

using text_search::Position;
using text_search::Range;

constexpr int shortly = 100;           // milliseconds after the last change
constexpr int transparency = 100;      // of 255: the text stays readable on every colour

// Whether two colours can't be told apart under the transparency above.
bool isAlike(const QColor &left, const QColor &right)
{
    constexpr int smallestDifference = 60;
    return std::abs(left.red() - right.red()) + std::abs(left.green() - right.green()) + std::abs(left.blue() - right.blue())
           < smallestDifference;
}

// The colour, or that of the text when it can't be seen on the background.
QColor visible(const TextStyler &styler, const std::optional<QColor> &colour)
{
    return !colour || isAlike(*colour, styler.theme().normalBackground()) ? styler.theme().normalText() : *colour;
}

} // namespace

MatchBackground::MatchBackground(DocumentTabs *tabs, TextStyler *styler, QObject *parent, int ownIndicator, const QString &themePart, DocumentTabs::Which which)
    : QObject(parent)
    , m_tabs(tabs)
    , m_which(which)
    , m_styler(styler)
    , m_indicator(ownIndicator)
    , m_themePart(themePart)
{
    m_soon.setSingleShot(true);
    m_soon.setInterval(shortly);
    connect(&m_soon, &QTimer::timeout, this, &MatchBackground::update);
    const auto followNow = [this] {
        if (!m_query.isEmpty())
            follow(m_tabs->textArea(m_which));
    };
    if (m_which == DocumentTabs::Which::InUse)
        connect(m_tabs, &DocumentTabs::currentChanged, this, followNow);
    else
        connect(m_tabs, &DocumentTabs::otherChanged, this, followNow);
    connect(m_styler, &TextStyler::themeChanged, this, [this] {
        if (!m_query.isEmpty())
            m_soon.start();
    });
}

MatchBackground::~MatchBackground() = default;

void MatchBackground::show(const text_search::Query &query)
{
    if (query == m_query)
        return;
    m_query = query;
    follow(m_query.isEmpty() ? nullptr : m_tabs->textArea(m_which));
}

QColor MatchBackground::colourIn(const TextStyler &styler, const QString &themePart)
{
    const ThemeStyle *part = styler.theme().global(themePart);
    if (part != nullptr && part_colors::isOff(*part, part_colors::Background))
        return {};
    return visible(styler, part == nullptr ? std::nullopt : part->background);
}

QColor MatchBackground::textColourIn(const TextStyler &styler, const QString &themePart)
{
    const ThemeStyle *part = styler.theme().global(themePart);
    return visible(styler, part == nullptr ? std::nullopt : part->foreground);
}

void MatchBackground::follow(ScintillaEditBase *area)
{
    if (m_area != area) {
        clear();
        if (m_area != nullptr) {
            m_area->send(SCI_INDICSETSTYLE, static_cast<Scintilla::uptr_t>(m_indicator), INDIC_HIDDEN);  // the other area can show the same text
            disconnect(m_area, nullptr, this, nullptr);
            m_area->removeEventFilter(this);
        }
        m_area = area;
        if (m_area != nullptr) {
            connect(m_area, &ScintillaEditBase::updateUi, &m_soon, qOverload<>(&QTimer::start));
            connect(m_area, &ScintillaEditBase::zoom, &m_soon, qOverload<>(&QTimer::start));
            connect(m_area, &ScintillaEditBase::modified, this, [this](Scintilla::ModificationFlags type) {
                // The backgrounds move along with the text: what was shown says no longer where they are.
                if (Scintilla::FlagSet(type, Scintilla::ModificationFlags::InsertText | Scintilla::ModificationFlags::DeleteText))
                    m_shown = {{-1, -1}};
            });
            m_area->installEventFilter(this);
        }
    }
    if (m_area != nullptr)
        m_soon.start();
    else
        m_soon.stop();
}

bool MatchBackground::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::Resize)
        m_soon.start();
    return QObject::eventFilter(watched, event);
}

void MatchBackground::clear()
{
    if (m_area != nullptr && !m_shown.empty()) {
        m_area->send(SCI_SETINDICATORCURRENT, m_indicator);
        m_area->send(SCI_INDICATORCLEARRANGE, 0, m_area->send(SCI_GETLENGTH));
    }
    m_shown.clear();
}

void MatchBackground::update()
{
    if (m_area == nullptr)
        return;
    const QColor colour = colourIn(*m_styler, m_themePart);
    const Scintilla::sptr_t wanted = colour.red() | (colour.green() << 8) | (colour.blue() << 16);
    const int shape = colour.isValid() ? INDIC_FULLBOX : INDIC_HIDDEN;
    if (m_area->send(SCI_INDICGETFORE, m_indicator) != wanted || m_area->send(SCI_INDICGETSTYLE, m_indicator) != shape) {
        m_area->send(SCI_INDICSETSTYLE, m_indicator, shape);
        m_area->send(SCI_INDICSETFORE, m_indicator, wanted);
        m_area->send(SCI_INDICSETALPHA, m_indicator, transparency);
        m_area->send(SCI_INDICSETOUTLINEALPHA, m_indicator, transparency);
        m_area->send(SCI_INDICSETUNDER, m_indicator, 1);
    }
    std::vector<Range> matches = matchesInView();
    // Filling tells that the text area changed, which brings us here again: then nothing is left to do.
    if (matches == m_shown)
        return;
    clear();
    m_area->send(SCI_SETINDICATORCURRENT, m_indicator);
    for (const Range &match : matches)
        m_area->send(SCI_INDICATORFILLRANGE, static_cast<Scintilla::uptr_t>(match.start), match.end - match.start);
    m_shown = std::move(matches);
}

std::vector<Range> MatchBackground::expressionsInView() const
{
    const auto ask = [this](unsigned int message, Position first, Position second = 0) {
        return m_area->send(message, static_cast<Scintilla::uptr_t>(first), second);
    };
    const Position length = ask(SCI_GETLENGTH, 0);
    const Range selected = text_search::selection(m_area);
    std::vector<Range> matches;
    // How far a match reaches isn't known: so much of the text around the part is read along, to begin with from the
    // start of a line. This runs after every key, so that it may take no time that can be noticed.
    constexpr Position around = 1 << 14;
    text_search::Manner manner{.until = QDeadlineTimer(50)};
    try {
        for (const Range &part : text_search::partsInView(m_area)) {
            Position start = std::max<Position>(part.start - around, 0);
            const Position lineStart = ask(SCI_POSITIONFROMLINE, ask(SCI_LINEFROMPOSITION, start));
            start = start - lineStart <= around ? lineStart : ask(SCI_POSITIONBEFORE, start + 1);
            const Position wantedEnd = std::min(part.end + around, length);
            const Position end = wantedEnd == length ? length : ask(SCI_POSITIONBEFORE, wantedEnd + 1);
            const text_search::TextPart text = text_search::textIn(m_area, {start, end});
            manner.mayBeEmptyAtStart = true;
            Position from = start;
            while (from <= part.end) {
                const auto match = m_query.expression->find(text, {from, end}, manner);
                if (!match || match->range.start >= part.end)
                    break;
                from = match->range.end;
                manner.mayBeEmptyAtStart = false;
                if (match->range.end > part.start && match->range.start < match->range.end && match->range != selected)
                    matches.push_back(match->range);
            }
        }
    } catch (const text_search::TakesTooLong &) {
        // The matches found in time have their background; the search itself tells that the expression takes too long.
    }
    return matches;
}

std::vector<Range> MatchBackground::matchesInView() const
{
    if (m_query.expression != nullptr)
        return expressionsInView();
    const Range selected = text_search::selection(m_area);
    const Position length = m_area->send(SCI_GETLENGTH);
    std::vector<Range> matches;
    Position searched = 0;
    for (const Range &part : text_search::partsInView(m_area)) {
        // A match can start before the part, and go on behind it.
        Position from = std::max(part.start - m_query.longestMatch(), searched);
        const Position to = std::min(part.end + m_query.longestMatch(), length);
        while (from < part.end) {
            const auto match = text_search::find(m_area, m_query, from, to);
            if (!match || match->start >= part.end)
                break;
            from = match->end;
            if (match->end > part.start && *match != selected)
                matches.push_back(*match);
        }
        searched = std::max(from, searched);
    }
    return matches;
}

} // namespace chrono_text
