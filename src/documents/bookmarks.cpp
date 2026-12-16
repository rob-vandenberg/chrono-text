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

#include "documents/bookmarks.h"

#include "search/text_search.h"
#include "search/wait_cursor.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QApplication>
#include <QClipboard>
#include <QMimeData>
#include <QRegularExpression>

#include <algorithm>
#include <set>

// --- Version ------------------------------------------------------------
// bookmarks.cpp 0.2.70

// --- Version history ----------------------------------------------------
// v0.2.70: Initial release

namespace chrono_text {

namespace bookmarks {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;

constexpr sptr_t mask = 1 << marker;

uptr_t number(sptr_t value)
{
    return static_cast<uptr_t>(value);
}

sptr_t lineStart(ScintillaEditBase *area, Line line)
{
    return line >= area->send(SCI_GETLINECOUNT) ? area->send(SCI_GETLENGTH) : area->send(SCI_POSITIONFROMLINE, number(line));
}

bool mayChange(ScintillaEditBase *area)
{
    return area->send(SCI_GETREADONLY) == 0;
}

void goTo(ScintillaEditBase *area, Line line)
{
    const sptr_t place = lineStart(area, line);
    text_search::select(area, {place, place});
}

Line lineOfCaret(ScintillaEditBase *area)
{
    return area->send(SCI_LINEFROMPOSITION, number(area->send(SCI_GETCURRENTPOS)));
}

struct Block {
    Line first = 0;
    Line last = 0;
};

// Lines that follow each other, joined.
std::vector<Block> blocksOf(const std::vector<Line> &lines)
{
    std::vector<Block> blocks;
    for (const Line line : lines) {
        if (blocks.empty() || blocks.back().last + 1 != line)
            blocks.push_back({line, line});
        else
            blocks.back().last = line;
    }
    return blocks;
}

void removeBlocks(ScintillaEditBase *area, const std::vector<Block> &blocks)
{
    area->send(SCI_BEGINUNDOACTION);
    for (auto block = blocks.rbegin(); block != blocks.rend(); ++block) {
        const Line lastOfText = area->send(SCI_GETLINECOUNT) - 1;
        sptr_t start = lineStart(area, block->first);
        const sptr_t end = lineStart(area, block->last + 1);
        // The last line has no line ending of its own: that of the line above goes, or an empty line would stay.
        if (block->last == lastOfText && block->first > 0 && lineStart(area, lastOfText) < end)
            start = area->send(SCI_GETLINEENDPOSITION, number(block->first - 1));
        if (start < end)
            area->send(SCI_DELETERANGE, number(start), end - start);
    }
    area->send(SCI_ENDUNDOACTION);
}

} // namespace

std::vector<Line> lines(ScintillaEditBase *area)
{
    std::vector<Line> found;
    for (Line line = area->send(SCI_MARKERNEXT, 0, mask); line >= 0; line = area->send(SCI_MARKERNEXT, number(line + 1), mask))
        found.push_back(line);
    return found;
}

void add(ScintillaEditBase *area, const std::vector<Line> &lines)
{
    const Line count = area->send(SCI_GETLINECOUNT);
    for (const Line line : lines) {
        if (line >= 0 && line < count && (area->send(SCI_MARKERGET, number(line)) & mask) == 0)
            area->send(SCI_MARKERADD, number(line), marker);
    }
}

void clear(ScintillaEditBase *area)
{
    area->send(SCI_MARKERDELETEALL, marker);
}

void toggleAt(ScintillaEditBase *area, Line line)
{
    if ((area->send(SCI_MARKERGET, number(line)) & mask) != 0)
        area->send(SCI_MARKERDELETE, number(line), marker);
    else
        area->send(SCI_MARKERADD, number(line), marker);
}

void toggle(ScintillaEditBase *area)
{
    std::set<Line> chosen;
    for (const text_search::Range &range : text_search::selections(area)) {
        const Line first = area->send(SCI_LINEFROMPOSITION, number(range.start));
        Line last = area->send(SCI_LINEFROMPOSITION, number(range.end));
        if (last > first && lineStart(area, last) == range.end)
            --last;  // nothing of this line is selected
        for (Line line = first; line <= last; ++line)
            chosen.insert(chosen.end(), line);
    }
    if (chosen.empty())
        chosen.insert(lineOfCaret(area));
    for (const Line line : chosen)
        toggleAt(area, line);
}

void invert(ScintillaEditBase *area)
{
    const Line count = area->send(SCI_GETLINECOUNT);
    constexpr Line many = 100'000;
    const WaitCursor cursor(count > many);
    for (Line line = 0; line < count; ++line)
        toggleAt(area, line);
}

void goToNext(ScintillaEditBase *area)
{
    Line found = area->send(SCI_MARKERNEXT, number(lineOfCaret(area) + 1), mask);
    if (found < 0)
        found = area->send(SCI_MARKERNEXT, 0, mask);
    if (found >= 0)
        goTo(area, found);
}

void goToPrevious(ScintillaEditBase *area)
{
    const Line here = lineOfCaret(area);
    Line found = here == 0 ? -1 : area->send(SCI_MARKERPREVIOUS, number(here - 1), mask);
    if (found < 0)
        found = area->send(SCI_MARKERPREVIOUS, number(area->send(SCI_GETLINECOUNT) - 1), mask);
    if (found >= 0)
        goTo(area, found);
}

void copyLines(ScintillaEditBase *area)
{
    QByteArray text;
    for (const Block &block : blocksOf(lines(area))) {
        const sptr_t start = lineStart(area, block.first);
        const sptr_t length = lineStart(area, block.last + 1) - start;
        text.append(reinterpret_cast<const char *>(area->send(SCI_GETRANGEPOINTER, number(start), length)), length);
    }
    if (!text.isEmpty())
        area->send(SCI_COPYTEXT, number(text.size()), reinterpret_cast<sptr_t>(text.constData()));
}

void cutLines(ScintillaEditBase *area)
{
    if (!mayChange(area))
        return;
    copyLines(area);
    removeLines(area);
}

void removeLines(ScintillaEditBase *area)
{
    const std::vector<Line> marked = lines(area);
    if (marked.empty() || !mayChange(area))
        return;
    // The line above would take over the bookmark of a line that goes.
    clear(area);
    removeBlocks(area, blocksOf(marked));
}

void removeOtherLines(ScintillaEditBase *area)
{
    const std::vector<Line> marked = lines(area);
    if (marked.empty() || !mayChange(area))
        return;
    std::vector<Block> others;
    Line from = 0;
    for (const Block &block : blocksOf(marked)) {
        if (from < block.first)
            others.push_back({from, block.first - 1});
        from = block.last + 1;
    }
    Line last = area->send(SCI_GETLINECOUNT) - 1;
    if (lineStart(area, last) == area->send(SCI_GETLENGTH))
        --last;  // the empty line behind the last line ending
    if (from <= last)
        others.push_back({from, last});
    removeBlocks(area, others);
}

void replaceLines(ScintillaEditBase *area)
{
    const QMimeData *data = QApplication::clipboard()->mimeData();
    const std::vector<Line> marked = lines(area);
    if (marked.empty() || data == nullptr || data->text().isEmpty() || !mayChange(area))
        return;
    static const QRegularExpression anyLineEnding(QStringLiteral("\r\n|\r|\n"));
    static const QRegularExpression lastLineEnding(QStringLiteral("(\r\n|\r|\n)\\z"));
    const sptr_t mode = area->send(SCI_GETEOLMODE);
    const QString ending = mode == SC_EOL_CRLF ? QStringLiteral("\r\n") : mode == SC_EOL_CR ? QStringLiteral("\r") : QStringLiteral("\n");
    // A copied line has a line ending, and the line it comes in has its own.
    const QByteArray text = data->text().remove(lastLineEnding).replace(anyLineEnding, ending).toUtf8();
    const Line before = area->send(SCI_GETLINECOUNT);
    clear(area);
    area->send(SCI_BEGINUNDOACTION);
    for (auto line = marked.rbegin(); line != marked.rend(); ++line) {
        area->send(SCI_SETTARGETRANGE, number(lineStart(area, *line)), area->send(SCI_GETLINEENDPOSITION, number(*line)));
        area->send(SCI_REPLACETARGET, number(text.size()), reinterpret_cast<sptr_t>(text.constData()));
    }
    area->send(SCI_ENDUNDOACTION);
    // Each stays on the first line of what came in.
    const Line addedPerLine = (area->send(SCI_GETLINECOUNT) - before) / static_cast<Line>(marked.size());
    std::vector<Line> moved;
    for (const Line line : marked)
        moved.push_back(line + static_cast<Line>(moved.size()) * addedPerLine);
    add(area, moved);
}

} // namespace bookmarks

} // namespace chrono_text
