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

#include "edit_commands/line_block.h"

#include "edit_commands/line_marks.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// line_block.cpp 0.2.76

// --- Version history ----------------------------------------------------
// v0.2.76: Comments, inserting, clipboard, On Selection, Paste Special and Read-Only
// v0.2.75: Initial release

namespace chrono_text {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;

uptr_t number(sptr_t value)
{
    return static_cast<uptr_t>(value);
}

std::size_t index(std::ptrdiff_t value)
{
    return static_cast<std::size_t>(value);
}

// Inside a character of more than one byte.
bool isInside(const QByteArray &text, qsizetype place)
{
    constexpr unsigned char kind = 0xC0;
    constexpr unsigned char following = 0x80;
    return place < text.size() && (static_cast<unsigned char>(text[place]) & kind) == following;
}

struct Common {
    qsizetype before = 0;  // bytes at the start that are the same
    qsizetype behind = 0;
};

Common commonOf(const QByteArray &old, const QByteArray &now)
{
    Common common;
    const qsizetype shortest = std::min(old.size(), now.size());
    while (common.before < shortest && old[common.before] == now[common.before])
        ++common.before;
    while (common.before > 0 && (isInside(old, common.before) || isInside(now, common.before)))
        --common.before;
    while (common.behind < shortest - common.before && old[old.size() - 1 - common.behind] == now[now.size() - 1 - common.behind])
        ++common.behind;
    while (common.behind > 0 && isInside(old, old.size() - common.behind))
        --common.behind;
    return common;
}

bool isBlank(char character)
{
    return character == ' ' || character == '\t';
}

// The place in `now` with as much text before it, blanks not counted: the commands that change a line only change its blanks.
qsizetype behindSameText(const QByteArray &old, qsizetype offset, const QByteArray &now)
{
    auto text = offset - std::count_if(old.begin(), old.begin() + offset, isBlank);
    const bool isBeforeText = offset < old.size() && !isBlank(old[offset]);
    qsizetype place = 0;
    for (; place < now.size() && (text > 0 || (isBeforeText && isBlank(now[place]))); ++place)
        text -= isBlank(now[place]) ? 0 : 1;
    return place;
}

QByteArray endingOf(ScintillaEditBase *area)
{
    const sptr_t mode = area->send(SCI_GETEOLMODE);
    return mode == SC_EOL_CRLF ? QByteArray("\r\n") : mode == SC_EOL_CR ? QByteArray("\r") : QByteArray("\n");
}

} // namespace

LineBlock::LineBlock(ScintillaEditBase *area, std::ptrdiff_t first, std::ptrdiff_t last)
    : m_area(area)
    , m_first(first)
    , m_start(area->send(SCI_POSITIONFROMLINE, number(first)))
{
    const sptr_t end = last + 1 < area->send(SCI_GETLINECOUNT) ? area->send(SCI_POSITIONFROMLINE, number(last + 1)) : area->send(SCI_GETLENGTH);
    m_text = QByteArray(reinterpret_cast<const char *>(area->send(SCI_GETRANGEPOINTER, number(m_start), end - m_start)), end - m_start);
    m_lines.reserve(index(last - first + 1));
    m_starts.reserve(index(last - first + 2));
    const char *text = m_text.constData();
    qsizetype start = 0;
    const auto add = [&](qsizetype textEnd, qsizetype lineEnd) {
        m_starts.push_back(start);
        m_lines.push_back({QByteArray::fromRawData(text + start, textEnd - start), QByteArray::fromRawData(text + textEnd, lineEnd - textEnd)});
        start = lineEnd;
    };
    for (qsizetype place = 0; place < m_text.size(); ++place) {
        if (text[place] != '\n' && text[place] != '\r')
            continue;
        const bool isPair = text[place] == '\r' && place + 1 < m_text.size() && text[place + 1] == '\n';
        add(place, place + (isPair ? 2 : 1));
        place = start - 1;
    }
    if (start < m_text.size() || m_lines.empty() || static_cast<std::ptrdiff_t>(m_lines.size()) < last - first + 1)
        add(m_text.size(), m_text.size());
    m_starts.push_back(m_text.size());
}

std::optional<LineBlock> LineBlock::of(ScintillaEditBase *area, Scope scope)
{
    if (area->send(SCI_GETREADONLY) != 0 || area->send(SCI_GETSELECTIONS) > 1 || area->send(SCI_SELECTIONISRECTANGLE) != 0)
        return std::nullopt;
    const sptr_t start = area->send(SCI_GETSELECTIONSTART);
    const sptr_t end = area->send(SCI_GETSELECTIONEND);
    const auto startOf = [area](sptr_t line) { return area->send(SCI_POSITIONFROMLINE, number(line)); };
    sptr_t first = area->send(SCI_LINEFROMPOSITION, number(start));
    sptr_t last = area->send(SCI_LINEFROMPOSITION, number(end));
    if (start != end) {
        if (last > first && startOf(last) == end)
            --last;  // nothing of this line is selected
    } else if (scope == Scope::WholeText) {
        first = 0;
        last = area->send(SCI_GETLINECOUNT) - 1;
        if (last > 0 && startOf(last) == area->send(SCI_GETLENGTH))
            --last;  // behind the last line ending is no line
    }
    LineBlock block(area, first, last);
    block.m_hasSelection = start != end;
    block.m_places = {block.placeOf(area->send(SCI_GETANCHOR)), block.placeOf(area->send(SCI_GETCURRENTPOS))};
    return block;
}

std::optional<LineBlock> LineBlock::ofColumns(ScintillaEditBase *area)
{
    if (area->send(SCI_GETREADONLY) != 0 || area->send(SCI_SELECTIONISRECTANGLE) == 0)
        return std::nullopt;
    const auto cornerOf = [area](sptr_t position, sptr_t beyond) {
        return Corner{area->send(SCI_LINEFROMPOSITION, number(position)), area->send(SCI_GETCOLUMN, number(position)) + beyond};
    };
    const Corner anchor = cornerOf(area->send(SCI_GETRECTANGULARSELECTIONANCHOR), area->send(SCI_GETRECTANGULARSELECTIONANCHORVIRTUALSPACE));
    const Corner caret = cornerOf(area->send(SCI_GETRECTANGULARSELECTIONCARET), area->send(SCI_GETRECTANGULARSELECTIONCARETVIRTUALSPACE));
    const auto [first, last] = std::minmax(anchor.line, caret.line);
    LineBlock block(area, first, last);
    block.m_hasSelection = true;
    block.m_anchorCorner = anchor;
    block.m_caretCorner = caret;
    block.m_columnTexts.resize(block.m_lines.size());
    const sptr_t rows = area->send(SCI_GETSELECTIONS);
    for (sptr_t row = 0; row < rows; ++row) {
        const sptr_t start = area->send(SCI_GETSELECTIONNSTART, number(row));
        const sptr_t end = area->send(SCI_GETSELECTIONNEND, number(row));
        const Place place = block.placeOf(start);
        if (index(place.line) < block.m_lines.size())
            block.m_columnTexts[index(place.line)] = block.m_lines[index(place.line)].text.mid(place.offset, end - start);
    }
    return block;
}

LineBlock::Place LineBlock::placeOf(std::ptrdiff_t position) const
{
    const sptr_t line = m_area->send(SCI_LINEFROMPOSITION, number(position));
    return {line - m_first, position - m_area->send(SCI_POSITIONFROMLINE, number(line))};
}

LineBlock::NewLine LineBlock::kept(std::size_t line) const
{
    const auto from = static_cast<std::ptrdiff_t>(line);
    return {m_lines[line].text, m_lines[line].ending, from, from};
}

void LineBlock::replaceTexts(const std::vector<QByteArray> &texts, const std::optional<Places> &places) const
{
    std::vector<NewLine> lines;
    lines.reserve(m_lines.size());
    for (std::size_t line = 0; line < m_lines.size(); ++line) {
        lines.push_back(kept(line));
        lines.back().text = texts[line];
    }
    replace(std::move(lines), places);
}

void LineBlock::reorder(const std::vector<std::ptrdiff_t> &order, const std::optional<Places> &places) const
{
    std::vector<NewLine> lines;
    lines.reserve(order.size());
    for (const std::ptrdiff_t line : order)
        lines.push_back(kept(index(line)));
    replace(std::move(lines), places);
}

void LineBlock::keep(const std::vector<bool> &isKept) const
{
    std::vector<NewLine> lines;
    for (std::size_t line = 0; line < m_lines.size(); ++line) {
        if (isKept[line])
            lines.push_back(kept(line));
    }
    replace(std::move(lines));
}

// Every line has an ending, but for the last: that one has one when the old last line had.
void LineBlock::fitEndings(std::vector<NewLine> &lines) const
{
    if (lines.empty())
        return;
    const QByteArray ending = endingOf(m_area);
    for (std::size_t line = 0; line + 1 < lines.size(); ++line) {
        if (lines[line].ending.isEmpty())
            lines[line].ending = ending;
    }
    const QByteArray &lastEnding = m_lines.back().ending;
    if (lastEnding.isEmpty() || lines.back().ending.isEmpty())
        lines.back().ending = lastEnding;
}

LineBlock::Edit LineBlock::editOfLine(std::size_t line, const NewLine &now) const
{
    const QByteArray &old = m_lines[line].text;
    const Common common = commonOf(old, now.text);
    const std::ptrdiff_t start = m_start + m_starts[line];
    return {start + common.before, start + old.size() - common.behind, now.text.sliced(common.before, now.text.size() - common.before - common.behind)};
}

std::vector<LineBlock::Edit> LineBlock::editsFor(const std::vector<NewLine> &lines, bool isInPlace) const
{
    std::vector<Edit> edits;
    const auto isSame = [&](std::size_t old, const NewLine &now) { return m_lines[old].text == now.text && m_lines[old].ending == now.ending; };
    const auto replaceLines = [&](std::size_t oldStart, std::size_t oldEnd, std::size_t start, std::size_t end) {
        if (oldStart == oldEnd && start == end)
            return;
        QByteArray text;
        for (std::size_t line = start; line < end; ++line)
            text += lines[line].text + lines[line].ending;
        edits.push_back({m_start + m_starts[oldStart], m_start + m_starts[oldEnd], std::move(text)});
    };
    if (isInPlace) {
        for (std::size_t line = 0; line < lines.size(); ++line) {
            if (m_lines[line].text != lines[line].text)
                edits.push_back(editOfLine(line, lines[line]));
        }
        return edits;
    }
    // What stays where it was separates the parts that change.
    std::size_t oldPlace = 0;
    std::size_t place = 0;
    const bool isOtherOrder = lines.size() == m_lines.size();
    for (std::size_t line = 0; line < lines.size(); ++line) {
        const NewLine &now = lines[line];
        const std::size_t old = isOtherOrder ? line : index(std::max<std::ptrdiff_t>(now.from, 0));
        if ((!isOtherOrder && (now.from < 0 || now.from != now.last)) || old < oldPlace || !isSame(old, now))
            continue;
        replaceLines(oldPlace, old, place, line);
        oldPlace = old + 1;
        place = line + 1;
    }
    replaceLines(oldPlace, m_lines.size(), place, lines.size());
    return edits;
}

LineBlock::Edit LineBlock::wholeEdit(const std::vector<NewLine> &lines) const
{
    QByteArray text;
    for (const NewLine &line : lines)
        text += line.text + line.ending;
    return {m_start, m_start + m_text.size(), std::move(text)};
}

LineBlock::Place LineBlock::follow(const Place &place, const std::vector<NewLine> &lines) const
{
    const auto count = static_cast<std::ptrdiff_t>(lines.size());
    if (index(place.line) >= m_lines.size())
        return {count, 0};
    std::ptrdiff_t offset = place.offset;
    std::ptrdiff_t next = count;  // the first line from below it
    for (std::ptrdiff_t line = 0; line < count; ++line) {
        const NewLine &now = lines[index(line)];
        if (now.from > place.line)
            next = std::min(next, line);
        if (now.from < 0 || place.line < now.from || place.line > now.last)
            continue;
        const bool isPart = line + 1 < count && lines[index(line + 1)].from == now.from;
        const bool isLaterPart = line > 0 && lines[index(line - 1)].from == now.from;
        if (isPart || isLaterPart) {  // one line that became several
            if (isPart && offset >= now.text.size()) {
                offset -= now.text.size();
                continue;
            }
            return {line, std::min<std::ptrdiff_t>(offset, now.text.size())};
        }
        const QByteArray &old = m_lines[index(place.line)].text;
        const Common common = commonOf(old, now.text);
        if (old.size() - offset <= common.behind)
            return {line, now.text.size() - (old.size() - offset)};
        if (offset <= common.before)
            return {line, offset};
        return {line, behindSameText(old, offset, now.text)};
    }
    return {next, 0};
}

LineBlock::Places LineBlock::placesIn(const std::vector<NewLine> &lines) const
{
    if (!m_hasSelection) {
        const Place caret = follow(m_places.caret, lines);
        return {caret, caret};
    }
    const auto count = static_cast<std::ptrdiff_t>(lines.size());
    const Place start{0, 0};
    const auto isBefore = [](const Place &a, const Place &b) { return std::pair(a.line, a.offset) < std::pair(b.line, b.offset); };
    const bool isCaretLast = isBefore(m_places.anchor, m_places.caret);
    const Place &oldEnd = isCaretLast ? m_places.caret : m_places.anchor;
    const bool isWhole = index(oldEnd.line) >= m_lines.size();
    const Place end = isWhole || count == 0 ? Place{count, 0} : Place{count - 1, lines.back().text.size()};
    return isCaretLast ? Places{start, end} : Places{end, start};
}

void LineBlock::select(const Places &places, std::ptrdiff_t count) const
{
    if (m_anchorCorner && m_caretCorner) {
        const auto put = [this](const Corner &corner, unsigned int message, unsigned int beyondMessage) {
            const sptr_t position = m_area->send(SCI_FINDCOLUMN, number(corner.line), corner.column);
            const bool isAtEnd = position == m_area->send(SCI_GETLINEENDPOSITION, number(corner.line));
            m_area->send(message, number(position));
            m_area->send(beyondMessage, isAtEnd ? number(std::max<sptr_t>(0, corner.column - m_area->send(SCI_GETCOLUMN, number(position)))) : 0);
        };
        put(*m_anchorCorner, SCI_SETRECTANGULARSELECTIONANCHOR, SCI_SETRECTANGULARSELECTIONANCHORVIRTUALSPACE);
        put(*m_caretCorner, SCI_SETRECTANGULARSELECTIONCARET, SCI_SETRECTANGULARSELECTIONCARETVIRTUALSPACE);
        return;
    }
    const auto positionOf = [&](const Place &place) {
        const sptr_t line = m_first + std::min(place.line, count);
        if (line >= m_area->send(SCI_GETLINECOUNT))
            return m_area->send(SCI_GETLENGTH);
        const sptr_t end = m_area->send(SCI_GETLINEENDPOSITION, number(line));
        return std::min<sptr_t>(m_area->send(SCI_POSITIONFROMLINE, number(line)) + place.offset, end);
    };
    m_area->send(SCI_SETSELECTION, number(positionOf(places.caret)), positionOf(places.anchor));
    m_area->send(SCI_CHOOSECARETX);
}

void LineBlock::replace(std::vector<NewLine> lines, const std::optional<Places> &places) const
{
    fitEndings(lines);
    bool isInPlace = lines.size() == m_lines.size();
    for (std::size_t line = 0; isInPlace && line < lines.size(); ++line)
        isInPlace = lines[line].from == static_cast<std::ptrdiff_t>(line) && lines[line].last == lines[line].from && lines[line].ending == m_lines[line].ending;
    std::vector<Edit> edits = editsFor(lines, isInPlace);
    if (edits.empty())
        return;
    if (edits.size() > mostChanges) {
        edits = {wholeEdit(lines)};
        isInPlace = false;
    }
    const Places now = places.value_or(placesIn(lines));
    const sptr_t firstVisible = m_area->send(SCI_GETFIRSTVISIBLELINE);
    const sptr_t shiftedRight = m_area->send(SCI_GETXOFFSET);

    m_area->send(SCI_BEGINUNDOACTION);
    if (!isInPlace) {
        MovedLines moved{m_first, static_cast<std::ptrdiff_t>(m_lines.size()), {}, {}};
        moved.lines.reserve(lines.size());
        for (const NewLine &line : lines)
            moved.lines.push_back({static_cast<int>(line.from), static_cast<int>(line.last)});
        LineMarks::of(m_area)->begin(std::move(moved));
    }
    for (auto edit = edits.rbegin(); edit != edits.rend(); ++edit) {
        m_area->send(SCI_SETTARGETRANGE, number(edit->start), edit->end);
        m_area->send(SCI_REPLACETARGET, number(edit->text.size()), reinterpret_cast<sptr_t>(edit->text.constData()));
    }
    if (!isInPlace)
        LineMarks::of(m_area)->end();
    m_area->send(SCI_ENDUNDOACTION);

    select(now, static_cast<std::ptrdiff_t>(lines.size()));
    m_area->send(SCI_SETFIRSTVISIBLELINE, number(firstVisible));
    m_area->send(SCI_SETXOFFSET, number(shiftedRight));
}

} // namespace chrono_text
