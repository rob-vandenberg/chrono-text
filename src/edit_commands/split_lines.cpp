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

#include "edit_commands/split_lines.h"

#include "edit_commands/line_block.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QHash>
#include <QWidget>

#include <algorithm>

// --- Version ------------------------------------------------------------
// split_lines.cpp 0.2.75

// --- Version history ----------------------------------------------------
// v0.2.75: Initial release

namespace chrono_text {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;

bool isBlank(char character)
{
    return character == ' ' || character == '\t';
}

// How wide the text is: in columns, or in pixels as it is drawn.
class Ruler
{
public:
    explicit Ruler(ScintillaEditBase *area)
        : m_area(area)
        , m_columns(lastEdgeColumn())
    {
        m_space = m_columns > 0 ? 1 : widthOf(" ", STYLE_DEFAULT);
        m_tab = std::max<sptr_t>(1, area->send(SCI_GETTABWIDTH) * m_space);
        m_room = m_columns > 0 ? m_columns : textWidth();
    }

    sptr_t room() const { return m_room; }
    // Where the text ends when this character starts at `from`.
    sptr_t after(sptr_t from, const QByteArray &character, sptr_t position)
    {
        if (character == "\t")
            return (from / m_tab + 1) * m_tab;
        return from + (m_columns > 0 ? 1 : widthOf(character, m_area->send(SCI_GETSTYLEAT, static_cast<uptr_t>(position))));
    }

private:
    sptr_t lastEdgeColumn() const
    {
        const sptr_t mode = m_area->send(SCI_GETEDGEMODE);
        if (mode == EDGE_NONE)
            return 0;
        if (mode != EDGE_MULTILINE)
            return m_area->send(SCI_GETEDGECOLUMN);
        sptr_t last = 0;
        for (uptr_t which = 0;; ++which) {
            const sptr_t column = m_area->send(SCI_GETMULTIEDGECOLUMN, which);
            if (column < 0)
                return last;
            last = std::max(last, column);
        }
    }
    sptr_t textWidth() const
    {
        sptr_t width = m_area->viewport()->width() - m_area->send(SCI_GETMARGINLEFT) - m_area->send(SCI_GETMARGINRIGHT);
        for (sptr_t margin = 0; margin < m_area->send(SCI_GETMARGINS); ++margin)
            width -= m_area->send(SCI_GETMARGINWIDTHN, static_cast<uptr_t>(margin));
        return std::max<sptr_t>(1, width);
    }
    sptr_t widthOf(const QByteArray &character, sptr_t style)
    {
        const auto known = m_widths.constFind({character, style});
        if (known != m_widths.constEnd())
            return *known;
        const sptr_t width = m_area->send(SCI_TEXTWIDTH, static_cast<uptr_t>(style), reinterpret_cast<sptr_t>(character.constData()));
        m_widths.insert({character, style}, width);
        return width;
    }

    ScintillaEditBase *m_area;
    sptr_t m_columns;
    sptr_t m_space = 1;
    sptr_t m_tab = 1;
    sptr_t m_room = 0;
    QHash<std::pair<QByteArray, sptr_t>, sptr_t> m_widths;
};

qsizetype characterEnd(const QByteArray &text, qsizetype place)
{
    constexpr unsigned char kind = 0xC0;
    constexpr unsigned char following = 0x80;
    do
        ++place;
    while (place < text.size() && (static_cast<unsigned char>(text[place]) & kind) == following);
    return place;
}

// The parts of a line. The blanks between two words stay at the end of the first: Join Lines then gives the same line again.
std::vector<QByteArray> partsOf(const QByteArray &text, sptr_t position, Ruler &ruler)
{
    std::vector<QByteArray> parts;
    qsizetype start = 0;
    qsizetype wordStart = 0;
    sptr_t width = 0;
    bool hasWord = false;  // in this part, before the word at `place`
    for (qsizetype place = 0; place < text.size();) {
        const bool isWordStart = !isBlank(text[place]) && (place == 0 || isBlank(text[place - 1]));
        if (isWordStart) {
            hasWord = wordStart > start || (wordStart == start && place > start && !isBlank(text[start]));
            wordStart = place;
        }
        const qsizetype end = characterEnd(text, place);
        width = ruler.after(width, text.sliced(place, end - place), position + place);
        if (!isBlank(text[place]) && width > ruler.room() && hasWord) {
            parts.push_back(text.sliced(start, wordStart - start));
            start = wordStart;
            hasWord = false;
            width = 0;
            place = wordStart;  // measured again from the start of its own line
            continue;
        }
        place = end;
    }
    parts.push_back(text.sliced(start));
    return parts;
}

} // namespace

void splitLines(ScintillaEditBase *area)
{
    const auto block = LineBlock::of(area, LineBlock::Scope::LineOfCaret);
    if (!block)
        return;
    Ruler ruler(area);
    std::vector<LineBlock::NewLine> lines;
    for (std::size_t line = 0; line < block->lines().size(); ++line) {
        const LineBlock::Line &old = block->lines()[line];
        const sptr_t position = area->send(SCI_POSITIONFROMLINE, static_cast<uptr_t>(block->first()) + line);
        for (const QByteArray &part : partsOf(old.text, position, ruler)) {
            lines.push_back(block->kept(line));
            lines.back().text = part;
        }
    }
    block->replace(std::move(lines));
}

} // namespace chrono_text
