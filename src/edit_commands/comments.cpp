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

#include "edit_commands/comments.h"

#include "edit_commands/blank_operations.h"
#include "edit_commands/line_block.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QByteArrayView>

#include <algorithm>
#include <optional>

// --- Version ------------------------------------------------------------
// comments.cpp 0.2.76

// --- Version history ----------------------------------------------------
// v0.2.76: Initial release

namespace chrono_text {

namespace comments {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;

struct Signs {
    QByteArray start;
    QByteArray end;             // empty: the comment goes on to the end of the line
    bool isAtLineStart = false; // not at the text of the line
    bool isOnEmptyLines = false;
};

Signs signsForLines(const QString &language)
{
    const languages::CommentSigns known = languages::commentsOf(language);
    const bool isBaan = language == QStringLiteral("baanc");
    const bool isAtLineStart = isBaan || language == QStringLiteral("fortran77");
    if (!known.line.isEmpty())
        return {known.line.toUtf8(), {}, isAtLineStart, isBaan};
    if (!known.start.isEmpty() && !known.end.isEmpty())
        return {known.start.toUtf8(), known.end.toUtf8(), isAtLineStart, isBaan};
    return {};
}

bool isWordCharacter(char character)
{
    return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') || (character >= '0' && character <= '9') || character == '_';
}

bool hasAt(QByteArrayView text, qsizetype place, const QByteArray &sign)
{
    return place >= 0 && place + sign.size() <= text.size() && text.sliced(place, sign.size()).compare(sign, Qt::CaseInsensitive) == 0;
}

struct Line {
    QByteArray text;
    qsizetype place = 0;  // where something came in or went
    qsizetype added = 0;  // there, in bytes; below zero: that many went
};

Line withSigns(const QByteArray &text, const Signs &signs)
{
    const blank_operations::Part part = blank_operations::withoutBlanks(text, true, true);
    const bool isEmpty = part.start == part.end;
    if (isEmpty)
        return signs.isOnEmptyLines ? Line{signs.start + text, 0, signs.start.size()} : Line{text};
    const qsizetype place = signs.isAtLineStart ? 0 : part.start;
    QByteArray now = text.first(place) + signs.start + ' ' + text.sliced(place, part.end - place);
    if (!signs.end.isEmpty())
        now += ' ' + signs.end;
    return {now + text.sliced(part.end), place, signs.start.size() + 1};
}

// Nothing when the line has no sign.
std::optional<Line> withoutSigns(const QByteArray &text, const Signs &signs)
{
    const blank_operations::Part part = blank_operations::withoutBlanks(text, true, true);
    const qsizetype place = signs.isAtLineStart ? 0 : part.start;
    if (!hasAt(text, place, signs.start))
        return std::nullopt;
    qsizetype from = place + signs.start.size();
    // "REMOVE" is no remark. Where the sign stands at the start of the line, the column makes the comment.
    if (!signs.isAtLineStart && isWordCharacter(signs.start.back()) && from < text.size() && isWordCharacter(text[from]))
        return std::nullopt;
    qsizetype end = part.end;
    if (!signs.end.isEmpty()) {
        end -= signs.end.size();
        if (end < from || !hasAt(text, end, signs.end))
            return std::nullopt;
    }
    if (from < end && text[from] == ' ')
        ++from;
    if (!signs.end.isEmpty() && end > from && text[end - 1] == ' ')
        --end;
    const QByteArray behind = signs.end.isEmpty() ? text.sliced(from) : text.sliced(from, end - from) + text.sliced(part.end);
    return Line{text.first(place) + behind, place, place - from};
}

struct Pair {
    qsizetype start = 0;
    qsizetype end = 0;  // where the second sign starts
};

// The nearest sign before `from` and behind `to` that belong together; those of other comments between them don't count.
std::optional<Pair> pairAround(QByteArrayView text, qsizetype from, qsizetype to, const QByteArray &start, const QByteArray &end)
{
    constexpr qsizetype none = -1;
    const auto before = [&](const QByteArray &sign, qsizetype last) { return last < 0 ? none : text.lastIndexOf(sign, last); };
    if (start == end) {
        const qsizetype open = before(start, from - 1);
        const qsizetype close = text.indexOf(start, to);
        // Only an odd one opens a comment.
        if (open == none || close == none || text.first(from).count(start) % 2 == 0)
            return std::nullopt;
        return Pair{open, close};
    }
    qsizetype opening = before(start, from - 1);
    qsizetype closing = before(end, from - end.size());
    for (int depth = 0;;) {
        if (opening == none)
            return std::nullopt;
        if (closing > opening) {
            ++depth;
            closing = before(end, closing - end.size());
        } else if (depth > 0) {
            --depth;
            opening = before(start, opening - 1);
        } else {
            break;
        }
    }
    qsizetype next = text.indexOf(start, to);
    qsizetype close = text.indexOf(end, to);
    const qsizetype first = close;
    for (int depth = 0; close != none;) {
        if (next != none && next < close) {
            ++depth;
            next = text.indexOf(start, next + start.size());
        } else if (depth > 0) {
            --depth;
            close = text.indexOf(end, close + end.size());
        } else {
            return Pair{opening, close};
        }
    }
    return first == none ? std::nullopt : std::optional(Pair{opening, first});
}

struct Selected {
    sptr_t start = 0;
    sptr_t end = 0;
    bool isCaretLast = true;
};

// Nothing for a block of columns, several carets, or a text that may not be changed.
std::optional<Selected> selected(ScintillaEditBase *area)
{
    if (area->send(SCI_GETREADONLY) != 0 || area->send(SCI_GETSELECTIONS) > 1 || area->send(SCI_SELECTIONISRECTANGLE) != 0)
        return std::nullopt;
    const sptr_t end = area->send(SCI_GETSELECTIONEND);
    return Selected{area->send(SCI_GETSELECTIONSTART), end, area->send(SCI_GETCURRENTPOS) == end};
}

void select(ScintillaEditBase *area, const Selected &place)
{
    area->send(SCI_SETSELECTION, static_cast<uptr_t>(place.isCaretLast ? place.end : place.start), place.isCaretLast ? place.start : place.end);
    area->send(SCI_CHOOSECARETX);
}

} // namespace

void changeLines(ScintillaEditBase *area, const QString &language, Change change)
{
    const Signs signs = signsForLines(language);
    const auto block = LineBlock::of(area, LineBlock::Scope::LineOfCaret);
    if (signs.start.isEmpty() || !block)
        return;
    std::vector<QByteArray> texts;
    LineBlock::Places places = block->places();
    for (const LineBlock::Line &line : block->lines()) {
        const std::optional<Line> without = change == Change::Add ? std::nullopt : withoutSigns(line.text, signs);
        Line now = without ? *without : change == Change::Remove ? Line{line.text} : withSigns(line.text, signs);
        // Without a selection there is one line, with the caret in it: it goes along with the text.
        if (std::ptrdiff_t &offset = places.caret.offset; !block->hasSelection() && offset >= now.place)
            offset = std::clamp<std::ptrdiff_t>(offset + now.added, now.place, now.text.size());
        texts.push_back(std::move(now.text));
    }
    if (block->hasSelection())
        block->replaceTexts(texts);
    else
        block->replaceTexts(texts, LineBlock::Places{places.caret, places.caret});
}

void addBlock(ScintillaEditBase *area, const QString &language)
{
    const languages::CommentSigns known = languages::commentsOf(language);
    if (known.start.isEmpty() || known.end.isEmpty()) {
        changeLines(area, language, Change::Add);
        return;
    }
    const std::optional<Selected> place = selected(area);
    if (!place)
        return;
    sptr_t start = place->start;
    sptr_t end = place->end;
    const sptr_t line = area->send(SCI_LINEFROMPOSITION, static_cast<uptr_t>(end));
    if (start == end) {
        start = area->send(SCI_GETLINEINDENTPOSITION, static_cast<uptr_t>(line));
        end = area->send(SCI_GETLINEENDPOSITION, static_cast<uptr_t>(line));
        const auto isBlank = [area](sptr_t at) { const sptr_t character = area->send(SCI_GETCHARAT, static_cast<uptr_t>(at)); return character == ' ' || character == '\t'; };
        while (end > start && isBlank(end - 1))
            --end;
    } else if (end == area->send(SCI_POSITIONFROMLINE, static_cast<uptr_t>(line))) {
        // Whole lines: the second sign stands at the end of the last one, not before the next.
        end = std::max(start, area->send(SCI_GETLINEENDPOSITION, static_cast<uptr_t>(line - 1)));
    }
    if (start == end)
        return;
    const QByteArray before = known.start.toUtf8() + ' ';
    const QByteArray behind = ' ' + known.end.toUtf8();
    area->send(SCI_BEGINUNDOACTION);
    area->send(SCI_INSERTTEXT, static_cast<uptr_t>(end), reinterpret_cast<sptr_t>(behind.constData()));
    area->send(SCI_INSERTTEXT, static_cast<uptr_t>(start), reinterpret_cast<sptr_t>(before.constData()));
    area->send(SCI_ENDUNDOACTION);
    const auto moved = [&](sptr_t position) { return position < start ? position : std::min(position, end) + before.size(); };
    select(area, {moved(place->start), moved(place->end), place->isCaretLast});
}

void removeBlock(ScintillaEditBase *area, const QString &language)
{
    const languages::CommentSigns known = languages::commentsOf(language);
    if (known.start.isEmpty() || known.end.isEmpty()) {
        changeLines(area, language, Change::Remove);
        return;
    }
    const std::optional<Selected> place = selected(area);
    if (!place)
        return;
    const QByteArrayView text(reinterpret_cast<const char *>(area->send(SCI_GETCHARACTERPOINTER)), area->send(SCI_GETLENGTH));
    QByteArray start = known.start.toUtf8();
    QByteArray end = known.end.toUtf8();
    // Letters in a sign: capitals don't count.
    const bool hasLetters = start.toLower() != start.toUpper();
    QByteArray small;
    if (hasLetters) {
        small = text.toByteArray().toLower();
        start = start.toLower();
        end = end.toLower();
    }
    const QByteArrayView searched = hasLetters ? QByteArrayView(small) : text;

    // The signs can be in the selection themselves, at both ends.
    sptr_t first = place->start;
    sptr_t last = place->end;
    const auto isSpace = [&](sptr_t at) { return text[at] == ' ' || text[at] == '\t' || text[at] == '\n' || text[at] == '\r'; };
    while (first < last && isSpace(first))
        ++first;
    while (last > first && isSpace(last - 1))
        --last;
    std::optional<Pair> pair;
    if (last - first >= start.size() + end.size() && searched.sliced(first).startsWith(start) && searched.first(last).endsWith(end))
        pair = Pair{first, last - end.size()};
    else
        pair = pairAround(searched, place->start, place->end, start, end);
    if (!pair)
        return;
    sptr_t inner = pair->start + start.size();
    sptr_t innerEnd = pair->end;
    const sptr_t outerEnd = innerEnd + end.size();
    if (inner < innerEnd && text[inner] == ' ')
        ++inner;
    if (inner < innerEnd && text[innerEnd - 1] == ' ')
        --innerEnd;
    const sptr_t outer = pair->start;
    area->send(SCI_BEGINUNDOACTION);
    area->send(SCI_DELETERANGE, static_cast<uptr_t>(innerEnd), outerEnd - innerEnd);
    area->send(SCI_DELETERANGE, static_cast<uptr_t>(outer), inner - outer);
    area->send(SCI_ENDUNDOACTION);
    const auto moved = [&](sptr_t position) {
        return position - (std::clamp(position, outer, inner) - outer) - (std::clamp(position, innerEnd, outerEnd) - innerEnd);
    };
    select(area, {moved(place->start), moved(place->end), place->isCaretLast});
}

} // namespace comments

} // namespace chrono_text
