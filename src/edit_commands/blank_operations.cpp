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

#include "edit_commands/blank_operations.h"

#include "edit_commands/line_block.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <algorithm>

// --- Version ------------------------------------------------------------
// blank_operations.cpp 0.2.75

// --- Version history ----------------------------------------------------
// v0.2.75: Initial release

namespace chrono_text {

namespace blank_operations {

namespace {

using Scope = LineBlock::Scope;

bool isBlank(char character)
{
    return character == ' ' || character == '\t';
}

// Characters count, and not their bytes.
bool startsCharacter(char byte)
{
    constexpr unsigned char kind = 0xC0;
    constexpr unsigned char following = 0x80;
    return (static_cast<unsigned char>(byte) & kind) != following;
}

qsizetype nextStop(qsizetype column, qsizetype tab)
{
    return (column / tab + 1) * tab;
}

template <typename Change>
void changeEach(ScintillaEditBase *area, Scope scope, const Change &change)
{
    const auto block = LineBlock::of(area, scope);
    if (!block)
        return;
    std::vector<QByteArray> texts;
    texts.reserve(block->lines().size());
    for (const LineBlock::Line &line : block->lines())
        texts.push_back(change(line.text, block->lines().size()));
    block->replaceTexts(texts);
}

qsizetype tabOf(ScintillaEditBase *area)
{
    return std::max<qsizetype>(1, area->send(SCI_GETTABWIDTH));
}

// Blanks from one column to another, with as many tabs as reach a stop.
QByteArray withTabs(qsizetype column, qsizetype end, qsizetype tab)
{
    QByteArray blanks;
    for (; nextStop(column, tab) <= end; column = nextStop(column, tab))
        blanks += '\t';
    return blanks + QByteArray(end - column, ' ');
}

} // namespace

Part withoutBlanks(const QByteArray &text, bool isLeading, bool isTrailing)
{
    Part part{0, text.size()};
    while (isTrailing && part.end > 0 && isBlank(text[part.end - 1]))
        --part.end;
    while (isLeading && part.start < part.end && isBlank(text[part.start]))
        ++part.start;
    return part;
}

void trim(ScintillaEditBase *area, bool isLeading, bool isTrailing)
{
    changeEach(area, Scope::WholeText, [&](const QByteArray &text, std::size_t) {
        const Part part = withoutBlanks(text, isLeading, isTrailing);
        return text.sliced(part.start, part.end - part.start);
    });
}

void tabsToSpaces(ScintillaEditBase *area)
{
    const qsizetype tab = tabOf(area);
    changeEach(area, Scope::WholeText, [tab](const QByteArray &text, std::size_t) {
        if (!text.contains('\t'))
            return text;
        QByteArray now;
        qsizetype column = 0;
        for (const char byte : text) {
            if (byte == '\t') {
                now += QByteArray(nextStop(column, tab) - column, ' ');
                column = nextStop(column, tab);
            } else {
                now += byte;
                column += startsCharacter(byte) ? 1 : 0;
            }
        }
        return now;
    });
}

void spacesToTabs(ScintillaEditBase *area, bool isOnlyLeading)
{
    const qsizetype tab = tabOf(area);
    changeEach(area, Scope::WholeText, [tab, isOnlyLeading](const QByteArray &text, std::size_t) {
        if (!text.contains(' '))
            return text;
        QByteArray now;
        qsizetype column = 0;
        for (qsizetype place = 0; place < text.size();) {
            if (!isBlank(text[place])) {
                if (isOnlyLeading)
                    return now + text.sliced(place);
                now += text[place];
                column += startsCharacter(text[place]) ? 1 : 0;
                ++place;
                continue;
            }
            const qsizetype start = place;
            qsizetype end = column;
            for (; place < text.size() && isBlank(text[place]); ++place)
                end = text[place] == '\t' ? nextStop(end, tab) : end + 1;
            const bool isBetweenWords = start > 0 && place < text.size() && place - start == 1 && text[start] == ' ';
            now += isBetweenWords ? QByteArray(" ") : withTabs(column, end, tab);
            column = end;
        }
        return now;
    });
}

void indent(ScintillaEditBase *area, bool isMore)
{
    const qsizetype tab = tabOf(area);
    const qsizetype own = area->send(SCI_GETINDENT);
    const qsizetype step = own > 0 ? own : tab;
    const bool hasTabs = area->send(SCI_GETUSETABS) != 0;
    changeEach(area, Scope::LineOfCaret, [=](const QByteArray &text, std::size_t count) {
        if (isMore && text.isEmpty() && count > 1)
            return text;  // as the Tab key does: an empty line among others stays empty
        qsizetype place = 0;
        qsizetype width = 0;
        for (; place < text.size() && isBlank(text[place]); ++place)
            width = text[place] == '\t' ? nextStop(width, tab) : width + 1;
        if (!isMore && width == 0)
            return text;
        width = isMore ? width + step : std::max<qsizetype>(0, width - step);
        return (hasTabs ? withTabs(0, width, tab) : QByteArray(width, ' ')) + text.sliced(place);
    });
}

} // namespace blank_operations

} // namespace chrono_text
