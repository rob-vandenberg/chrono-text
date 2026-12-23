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

#include "theme_editor/sample_marks.h"

#include "documents/bookmarks.h"
#include "editor_themes/own_parts.h"
#include "highlights/bracket_look.h"
#include "view/hidden_lines.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <algorithm>
#include <cmath>

// --- Version ------------------------------------------------------------
// sample_marks.cpp 1.2.160

// --- Version history ----------------------------------------------------
// v1.2.160: Files with clear names and places
// v0.2.105: Only the signs to fold themselves are signs; a wider place to click on the bar of the change history
// v0.2.101: Brackets whose colors are switched off
// v0.2.100: Initial release

namespace chrono_text {

namespace {

constexpr int numbersMargin = 0;
constexpr int bookmarkMargin = 1;
constexpr int changeMargin = 2;
constexpr int foldMargin = 3;

struct Change {
    int marker;
    const char *part;
};
constexpr std::array<Change, 4> changes{{
    {SC_MARKNUM_HISTORY_MODIFIED, "Change History modified"},
    {SC_MARKNUM_HISTORY_SAVED, "Change History saved"},
    {SC_MARKNUM_HISTORY_REVERTED_TO_ORIGIN, "Change History revert origin"},
    {SC_MARKNUM_HISTORY_REVERTED_TO_MODIFIED, "Change History revert modified"},
}};

// The order of the parts, from left to right.
enum Order { BookmarkMargin = -20, BookmarkSign, HiddenArrows, ChangeMargin, FirstChange, FoldMarginItself = FirstChange + 4, Folds, ActiveFold };

int ask(const ScintillaEditBase *area, unsigned int message, int first = 0, int second = 0)
{
    return static_cast<int>(area->send(message, static_cast<Scintilla::uptr_t>(first), second));
}

int characterAt(const ScintillaEditBase *area, int position)
{
    return ask(area, SCI_GETCHARAT, position);
}

} // namespace

SampleMarks::SampleMarks(ScintillaEditBase *area)
    : m_area(area)
{
}

void SampleMarks::fitGuides()
{
    const int tab = ask(m_area, SCI_GETTABWIDTH);
    int deepest = 0;
    for (int line = 0; line < sample_place::lines(m_area); ++line)
        deepest = std::max(deepest, ask(m_area, SCI_GETLINEINDENTATION, line));
    // A guide stands inside the indentation, never at its end.
    ask(m_area, SCI_SETINDENT, deepest > tab ? tab : std::max(1, deepest / 2));
}

void SampleMarks::setStyle(int position, int style)
{
    ask(m_area, SCI_STARTSTYLING, position);
    ask(m_area, SCI_SETSTYLING, 1, style);
    ask(m_area, SCI_STARTSTYLING, ask(m_area, SCI_GETLENGTH));  // all of it has its colors
}

void SampleMarks::clear()
{
    BracketLook::of(m_area)->clear();
    if (m_alone >= 0)
        setStyle(m_alone, m_styleOfAlone);
    m_alone = -1;
    m_pair = {-1, -1};
}

void SampleMarks::show(const std::pair<int, int> &selected, bool lightsFolds)
{
    m_lightsFolds = lightsFolds;
    ask(m_area, SCI_MARKERDELETEALL, bookmarks::marker);
    ask(m_area, SCI_MARKERADD, m_lines.bookmark, bookmarks::marker);
    for (std::size_t index = 0; index < changes.size(); ++index) {
        ask(m_area, SCI_MARKERDELETEALL, changes[index].marker);
        ask(m_area, SCI_MARKERADD, m_lines.changes[index], changes[index].marker);
    }
    findBrackets(selected);
    if (m_pair.first >= 0)
        BracketLook::of(m_area)->lightPair(m_pair.first, m_pair.second);
    // The text area lights one pair or one lonely bracket, not both: this one gets the look itself.
    if (m_alone >= 0) {
        m_styleOfAlone = ask(m_area, SCI_GETSTYLEINDEXAT, m_alone);
        setStyle(m_alone, STYLE_BRACEBAD);
        BracketLook::of(m_area)->addAlone(m_alone, m_styleOfAlone);
    }
}

bool SampleMarks::isSeenElsewhere(int position, int partner) const
{
    const int style = ask(m_area, SCI_GETSTYLEINDEXAT, position);
    const int length = ask(m_area, SCI_GETLENGTH);
    for (int at = 0; at < length; ++at) {
        const int character = characterAt(m_area, at);
        if (at != position && at != partner && character > ' ' && ask(m_area, SCI_GETSTYLEINDEXAT, at) == style)
            return true;
    }
    return false;
}

void SampleMarks::findBrackets(const std::pair<int, int> &selected)
{
    const int length = ask(m_area, SCI_GETLENGTH);
    const auto isFree = [&](int position) {
        return (position < selected.first || position >= selected.second) && sample_place::isShown(m_area, sample_place::lineOf(m_area, position));
    };
    std::pair<int, int> far{-1, -1};
    for (int at = 0; at < length; ++at) {
        const int character = characterAt(m_area, at);
        const bool isOpening = character == '(' || character == '[' || character == '{';
        if (!isOpening && character != ')' && character != ']' && character != '}')
            continue;
        const int partner = ask(m_area, SCI_BRACEMATCH, at);
        if (partner < 0) {
            if (m_alone < 0 && isFree(at))
                m_alone = at;
        } else if (isOpening && m_pair.first < 0 && isFree(at) && isFree(partner) && isSeenElsewhere(at, partner)) {
            // Beside each other is best.
            if (sample_place::lineOf(m_area, at) == sample_place::lineOf(m_area, partner))
                m_pair = {at, partner};
            else if (far.first < 0)
                far = {at, partner};
        }
    }
    if (m_pair.first < 0)
        m_pair = far;
}

std::optional<int> SampleMarks::styleAt(int position) const
{
    return position == m_alone && m_alone >= 0 ? std::optional(m_styleOfAlone) : std::nullopt;
}

void SampleMarks::addMargins(std::vector<SampleSpot> &spots, int caret) const
{
    const int height = sample_place::lineHeight(m_area);
    const int everything = m_area->viewport()->height();
    std::array<QRect, foldMargin + 1> margins;
    int left = 0;
    for (int margin = numbersMargin; margin <= foldMargin; ++margin) {
        const int width = ask(m_area, SCI_GETMARGINWIDTHN, margin);
        margins[static_cast<std::size_t>(margin)] = QRect(left, 0, width, everything);
        left += width;
    }
    // The block with the caret has a color of its own.
    const int caretLine = sample_place::lineOf(m_area, caret);
    const auto isHead = [this](int line) { return (ask(m_area, SCI_GETFOLDLEVEL, line) & SC_FOLDLEVELHEADERFLAG) != 0; };
    const int head = isHead(caretLine) ? caretLine : ask(m_area, SCI_GETFOLDPARENT, caretLine);
    const int tail = head < 0 ? -1 : ask(m_area, SCI_GETLASTCHILD, head, -1);
    // The bar of the change history is narrow, so half its width beside it belongs to it too, but not over a sign.
    const int beside = margins[changeMargin].width() / 2;
    const auto add = [&](int margin, int line, const QString &part, int order, int before = 0, int after = 0) {
        const QRect &whole = margins[static_cast<std::size_t>(margin)];
        if (whole.width() > 0)
            spots.push_back({part, QRect(whole.left() - before, sample_place::top(m_area, sample_place::lineStart(m_area, line)), before + whole.width() + after, height), order});
    };
    for (int line = 0; line < sample_place::lines(m_area); ++line) {
        if (!sample_place::isShown(m_area, line))
            continue;
        const auto signs = static_cast<unsigned int>(ask(m_area, SCI_MARKERGET, line));
        const auto has = [signs](int marker) { return (signs & (1U << static_cast<unsigned int>(marker))) != 0; };
        if (has(bookmarks::marker))
            add(bookmarkMargin, line, own_parts::bookmarkSign, BookmarkSign);
        const bool hasArrows = has(HiddenLines::beginMarker) || has(HiddenLines::endMarker);
        if (hasArrows)
            add(bookmarkMargin, line, own_parts::hiddenArrows, HiddenArrows);
        if (isHead(line)) {
            const bool isActive = m_lightsFolds && head >= 0 && line >= head && line <= tail;
            add(foldMargin, line, isActive ? QStringLiteral("Fold active") : QStringLiteral("Fold"), isActive ? ActiveFold : Folds);
        }
        for (std::size_t index = 0; index < changes.size(); ++index) {
            if (has(changes[index].marker)) {
                add(changeMargin, line, QLatin1String(changes[index].part), FirstChange + static_cast<int>(index), hasArrows || has(bookmarks::marker) ? 0 : beside,
                    isHead(line) && margins[foldMargin].width() > 0 ? 0 : beside);
            }
        }
    }
    const auto addMargin = [&](int margin, const char *part, int order, int wider = 0) {
        if (const QRect &whole = margins[static_cast<std::size_t>(margin)]; whole.width() > 0)
            spots.push_back({QLatin1String(part), whole.adjusted(-wider, 0, wider, 0), order});
    };
    // The first that has a place gets the click.
    addMargin(changeMargin, "Change History margin", ChangeMargin, beside);
    addMargin(bookmarkMargin, "Bookmark margin", BookmarkMargin);
    addMargin(foldMargin, "Fold margin", FoldMarginItself);
}

void SampleMarks::addGuides(std::vector<SampleSpot> &spots) const
{
    constexpr int besideGuide = 2;
    const int unit = std::max(1, ask(m_area, SCI_GETINDENT));
    const double column = sample_place::columnWidth(m_area);
    for (int line = 0; line < sample_place::lines(m_area); ++line) {
        const int indent = ask(m_area, SCI_GETLINEINDENTATION, line);
        if (indent <= unit || !sample_place::isShown(m_area, line))
            continue;
        const int start = sample_place::lineStart(m_area, line);
        const int left = sample_place::across(m_area, start);
        const int top = sample_place::top(m_area, start);
        for (int at = unit; at < indent; at += unit)
            spots.push_back({QStringLiteral("Indent guideline style"),
                             QRect(left + static_cast<int>(std::floor(at * column)) - besideGuide, top, 2 * besideGuide + 1, sample_place::lineHeight(m_area)), start});
    }
}

std::vector<SampleSpot> SampleMarks::spots(int caret) const
{
    std::vector<SampleSpot> spots;
    addMargins(spots, caret);
    for (const auto &[position, part] : {std::pair(m_pair.first, "Brace highlight style"), std::pair(m_pair.second, "Brace highlight style"), std::pair(m_alone, "Bad brace colour")}) {
        if (position < 0)
            continue;
        for (const QRect &place : sample_place::around(m_area, position, position + 1))
            spots.push_back({QLatin1String(part), place, position, sample_place::besideWords});
    }
    addGuides(spots);
    return spots;
}

} // namespace chrono_text
