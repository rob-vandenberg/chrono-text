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

#include "edit_commands/line_operations.h"

#include "edit_commands/blank_operations.h"
#include "edit_commands/line_block.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QByteArrayView>
#include <QSet>

#include <algorithm>
#include <numeric>

// --- Version ------------------------------------------------------------
// line_operations.cpp 0.2.75

// --- Version history ----------------------------------------------------
// v0.2.75: Initial release

namespace chrono_text {

namespace line_operations {

namespace {

using Scope = LineBlock::Scope;
using NewLine = LineBlock::NewLine;

bool isBlank(char character)
{
    return character == ' ' || character == '\t';
}

std::vector<NewLine> allOf(const LineBlock &block)
{
    std::vector<NewLine> lines;
    for (std::size_t line = 0; line < block.lines().size(); ++line)
        lines.push_back(block.kept(line));
    return lines;
}

} // namespace

void duplicate(ScintillaEditBase *area)
{
    const auto block = LineBlock::of(area, Scope::LineOfCaret);
    if (!block)
        return;
    std::vector<NewLine> lines = allOf(*block);
    for (const LineBlock::Line &line : block->lines())
        lines.push_back({line.text, line.ending});
    // A selection up to the start of the next line ends where the copy starts now.
    block->replace(std::move(lines), block->places());
}

void removeDuplicates(ScintillaEditBase *area, bool isOnlyNext)
{
    const auto block = LineBlock::of(area, Scope::WholeText);
    if (!block)
        return;
    const std::vector<LineBlock::Line> &lines = block->lines();
    std::vector<bool> isKept(lines.size(), true);
    QSet<QByteArrayView> seen;
    for (std::size_t line = 0; line < lines.size(); ++line) {
        if (isOnlyNext) {
            isKept[line] = line == 0 || lines[line].text != lines[line - 1].text;
        } else {
            const qsizetype before = seen.size();
            seen.insert(lines[line].text);
            isKept[line] = seen.size() > before;
        }
    }
    block->keep(isKept);
}

void removeEmpty(ScintillaEditBase *area, bool isWithBlanks)
{
    const auto block = LineBlock::of(area, Scope::WholeText);
    if (!block)
        return;
    std::vector<bool> isKept;
    for (const LineBlock::Line &line : block->lines())
        isKept.push_back(isWithBlanks ? !std::all_of(line.text.begin(), line.text.end(), isBlank) : !line.text.isEmpty());
    block->keep(isKept);
}

void join(ScintillaEditBase *area)
{
    const auto block = LineBlock::of(area, Scope::LineOfCaret);
    if (!block || block->lines().size() < 2)
        return;
    NewLine one{{}, block->lines().back().ending, 0, static_cast<std::ptrdiff_t>(block->lines().size()) - 1};
    for (const LineBlock::Line &line : block->lines()) {
        if (!one.text.isEmpty() && !line.text.isEmpty() && !isBlank(one.text.back()) && !isBlank(line.text.front()))
            one.text += ' ';
        one.text += line.text;
    }
    block->replace({one});
}

void endingsToSpaces(ScintillaEditBase *area, bool isTrimmed)
{
    const auto block = LineBlock::of(area, Scope::WholeText);
    if (!block)
        return;
    const auto count = static_cast<std::ptrdiff_t>(block->lines().size());
    NewLine one{{}, block->lines().back().ending, 0, count - 1};
    LineBlock::Place caret = block->places().caret;
    const std::ptrdiff_t caretLine = caret.line;
    if (caretLine >= count)
        caret = {1, 0};
    for (std::ptrdiff_t line = 0; line < count; ++line) {
        const QByteArray &text = block->lines()[static_cast<std::size_t>(line)].text;
        const blank_operations::Part part = isTrimmed ? blank_operations::withoutBlanks(text, true, true) : blank_operations::Part{0, text.size()};
        if (line > 0)
            one.text += ' ';
        if (line == caretLine)
            caret = {0, one.text.size() + std::clamp<std::ptrdiff_t>(caret.offset - part.start, 0, part.end - part.start)};
        one.text += text.sliced(part.start, part.end - part.start);
    }
    if (block->hasSelection())
        block->replace({one});
    else
        block->replace({one}, LineBlock::Places{caret, caret});
}

void move(ScintillaEditBase *area, bool isDown)
{
    const auto chosen = LineBlock::of(area, Scope::LineOfCaret);
    if (!chosen)
        return;
    const auto number = [](std::ptrdiff_t value) { return static_cast<Scintilla::uptr_t>(value); };
    const auto count = static_cast<std::ptrdiff_t>(chosen->lines().size());
    const std::ptrdiff_t neighbor = isDown ? chosen->first() + count : chosen->first() - 1;
    const std::ptrdiff_t lastOfText = area->send(SCI_GETLINECOUNT) - 1;
    // Behind the last line ending is no line to change places with, nor one to move.
    const auto isNoLine = [&](std::ptrdiff_t line) {
        return line < 0 || line > lastOfText || (line == lastOfText && area->send(SCI_POSITIONFROMLINE, number(line)) == area->send(SCI_GETLENGTH));
    };
    if (isNoLine(neighbor) || isNoLine(chosen->first()))
        return;
    const LineBlock both = LineBlock::ofLines(area, std::min(chosen->first(), neighbor), count + 1);
    std::vector<std::ptrdiff_t> order(static_cast<std::size_t>(count + 1));
    std::iota(order.begin(), order.end(), 0);
    if (isDown)
        std::rotate(order.begin(), order.end() - 1, order.end());
    else
        std::rotate(order.begin(), order.begin() + 1, order.end());
    LineBlock::Places places = chosen->places();
    if (isDown) {
        ++places.anchor.line;
        ++places.caret.line;
    }
    both.reorder(order, places);
    area->send(SCI_SCROLLCARET);
}

void insertEmpty(ScintillaEditBase *area, bool isBelow)
{
    const auto block = LineBlock::of(area, Scope::LineOfCaret);
    if (!block)
        return;
    std::vector<NewLine> lines = allOf(*block);
    const std::ptrdiff_t place = isBelow ? static_cast<std::ptrdiff_t>(lines.size()) : 0;
    lines.insert(lines.begin() + place, NewLine{});
    const LineBlock::Place caret{place, 0};
    block->replace(std::move(lines), LineBlock::Places{caret, caret});
    area->send(SCI_SCROLLCARET);
}

} // namespace line_operations

} // namespace chrono_text
