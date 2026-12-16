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

#include "edit_commands/letter_case.h"

#include "edit_commands/line_marks.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QChar>
#include <QRandomGenerator>
#include <QString>
#include <QStringDecoder>

#include <algorithm>
#include <vector>

// --- Version ------------------------------------------------------------
// letter_case.cpp 0.2.75

// --- Version history ----------------------------------------------------
// v0.2.75: Initial release

namespace chrono_text {

namespace letter_case {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;

uptr_t number(sptr_t value)
{
    return static_cast<uptr_t>(value);
}

// One character of a text in UTF-8; a byte that belongs to none has no code and stays what it is.
struct Character {
    char32_t code = 0;
    qsizetype size = 1;
    bool isKnown = false;
};

Character characterAt(const QByteArray &text, qsizetype place)
{
    const auto first = static_cast<unsigned char>(text[place]);
    constexpr unsigned char ascii = 0x80;
    if (first < ascii)
        return {first, 1, true};
    const qsizetype size = first >= 0xF0 ? 4 : first >= 0xE0 ? 3 : first >= 0xC2 ? 2 : 0;
    if (size == 0 || place + size > text.size())
        return {};
    QStringDecoder decoder(QStringDecoder::Utf8, QStringDecoder::Flag::Stateless);
    const QString decoded = decoder.decode(QByteArrayView(text).sliced(place, size));
    const QList<uint> codes = decoded.toUcs4();
    if (decoder.hasError() || codes.size() != 1)
        return {};
    return {codes.front(), size, true};
}

bool isWordCharacter(char32_t code)
{
    return QChar::isLetterOrNumber(code) || QChar::isMark(code) || code == U'_';
}

bool isApostrophe(char32_t code)
{
    return code == U'\'' || code == U'\u2019';
}

void append(QByteArray &text, char32_t code)
{
    text += QString::fromUcs4(&code, 1).toUtf8();
}

class Converter
{
public:
    explicit Converter(To to) : m_to(to) {}

    QByteArray converted(const QByteArray &text, bool startsInWord)
    {
        m_isInWord = startsInWord;
        m_startsSentence = true;
        m_endsSentence = false;
        m_isEmptyLine = false;
        QByteArray now;
        now.reserve(text.size());
        for (qsizetype place = 0; place < text.size();) {
            const Character character = characterAt(text, place);
            const qsizetype next = place + character.size;
            const char32_t code = character.isKnown ? character.code : 0;
            const char32_t changed = change(code);
            if (!character.isKnown || changed == code)
                now += text.sliced(place, character.size);
            else
                append(now, changed);
            follow(code, isApostrophe(code) && next < text.size() && QChar::isLetter(characterAt(text, next).code));
            place = next;
        }
        return now;
    }

private:
    char32_t change(char32_t code) const
    {
        if (!QChar::isLetter(code))
            return code;
        switch (m_to) {
        case To::Proper:
            return m_isInWord ? QChar::toLower(code) : QChar::toTitleCase(code);
        case To::ProperBlend:
            return m_isInWord ? code : QChar::toTitleCase(code);
        case To::Sentence:
            return m_startsSentence ? QChar::toTitleCase(code) : QChar::toLower(code);
        case To::SentenceBlend:
            return m_startsSentence ? QChar::toTitleCase(code) : code;
        case To::Inverted:
            return QChar::isUpper(code) ? QChar::toLower(code) : QChar::toUpper(code);
        case To::Random:
            return QRandomGenerator::global()->bounded(2) == 0 ? QChar::toLower(code) : QChar::toUpper(code);
        }
        return code;
    }

    void follow(char32_t code, bool isInsideWord)
    {
        m_isInWord = isWordCharacter(code) || (m_isInWord && isInsideWord);
        if (QChar::isLetterOrNumber(code))
            m_startsSentence = false;
        if (m_endsSentence && QChar::isSpace(code))
            m_startsSentence = true;
        m_endsSentence = code == U'.' || code == U'!' || code == U'?';
        if (code == U'\n' || code == U'\r') {
            m_startsSentence = m_startsSentence || (m_isEmptyLine && !(code == U'\n' && m_before == U'\r'));
            m_isEmptyLine = true;
        } else if (!QChar::isSpace(code)) {
            m_isEmptyLine = false;
        }
        m_before = code;
    }

    To m_to;
    bool m_isInWord = false;
    bool m_startsSentence = true;
    bool m_endsSentence = false;
    bool m_isEmptyLine = false;  // nothing since the last line ending
    char32_t m_before = 0;
};

struct Part {
    sptr_t start = 0;
    sptr_t end = 0;
    sptr_t added = 0;  // bytes
};

// Line by line, so that bookmarks stay.
void replaceChanged(ScintillaEditBase *area, sptr_t start, const QByteArray &old, const QByteArray &now)
{
    struct Piece {
        qsizetype oldStart, oldEnd, start, end;
    };
    std::vector<Piece> pieces;
    qsizetype oldStart = 0;
    qsizetype place = 0;
    while (oldStart < old.size()) {  // the line endings are the same in both
        const qsizetype oldBreak = old.indexOf('\n', oldStart);
        const qsizetype nowBreak = now.indexOf('\n', place);
        const Piece piece{oldStart, oldBreak < 0 ? old.size() : oldBreak, place, nowBreak < 0 ? now.size() : nowBreak};
        if (QByteArrayView(old).sliced(piece.oldStart, piece.oldEnd - piece.oldStart) != QByteArrayView(now).sliced(piece.start, piece.end - piece.start))
            pieces.push_back(piece);
        oldStart = piece.oldEnd + 1;
        place = piece.end + 1;
    }
    if (pieces.size() > mostChanges) {
        const sptr_t first = area->send(SCI_LINEFROMPOSITION, number(start));
        const sptr_t count = area->send(SCI_LINEFROMPOSITION, number(start + old.size())) - first + 1;
        MovedLines same{first, count, {}, {}};
        same.lines.reserve(static_cast<std::size_t>(count));
        for (int line = 0; line < static_cast<int>(count); ++line)
            same.lines.push_back({line, line});
        LineMarks::of(area)->begin(std::move(same));
        area->send(SCI_SETTARGETRANGE, number(start), start + old.size());
        area->send(SCI_REPLACETARGET, number(now.size()), reinterpret_cast<sptr_t>(now.constData()));
        LineMarks::of(area)->end();
        return;
    }
    for (auto piece = pieces.rbegin(); piece != pieces.rend(); ++piece) {
        area->send(SCI_SETTARGETRANGE, number(start + piece->oldStart), start + piece->oldEnd);
        area->send(SCI_REPLACETARGET, number(piece->end - piece->start), reinterpret_cast<sptr_t>(now.constData() + piece->start));
    }
}

} // namespace

void convert(ScintillaEditBase *area, To to)
{
    if (area->send(SCI_GETREADONLY) != 0 || area->send(SCI_GETSELECTIONEMPTY) != 0)
        return;
    const sptr_t count = area->send(SCI_GETSELECTIONS);
    std::vector<Part> parts;
    for (sptr_t selection = 0; selection < count; ++selection)
        parts.push_back({area->send(SCI_GETSELECTIONNSTART, number(selection)), area->send(SCI_GETSELECTIONNEND, number(selection))});
    std::sort(parts.begin(), parts.end(), [](const Part &a, const Part &b) { return a.start < b.start; });

    struct Change {
        sptr_t start = 0;
        QByteArray old;
        QByteArray now;
    };
    std::vector<Change> changes;
    Converter converter(to);
    for (Part &part : parts) {
        const sptr_t length = part.end - part.start;
        const QByteArray old(reinterpret_cast<const char *>(area->send(SCI_GETRANGEPOINTER, number(part.start), length)), length);
        const sptr_t before = area->send(SCI_POSITIONBEFORE, number(part.start));
        const QByteArray previous(reinterpret_cast<const char *>(area->send(SCI_GETRANGEPOINTER, number(before), part.start - before)), part.start - before);
        const bool startsInWord = !previous.isEmpty() && isWordCharacter(characterAt(previous, 0).code);
        const QByteArray now = converter.converted(old, startsInWord);
        part.added = now.size() - old.size();
        if (now != old)
            changes.push_back({part.start, old, now});
    }
    if (changes.empty())
        return;

    // Every end of a selection is an end of one of the parts.
    std::vector<sptr_t> addedBefore{0};
    for (const Part &part : parts)
        addedBefore.push_back(addedBefore.back() + part.added);
    const auto moved = [&](sptr_t position) {
        const auto behind = std::partition_point(parts.begin(), parts.end(), [position](const Part &part) { return part.end <= position && part.start < position; });
        return position + addedBefore[static_cast<std::size_t>(behind - parts.begin())];
    };
    struct Selection {
        sptr_t caret, caretBeyond, anchor, anchorBeyond;
    };
    const bool isColumns = area->send(SCI_SELECTIONISRECTANGLE) != 0;
    std::vector<Selection> selections;
    if (isColumns) {
        selections.push_back({moved(area->send(SCI_GETRECTANGULARSELECTIONCARET)), area->send(SCI_GETRECTANGULARSELECTIONCARETVIRTUALSPACE),
                              moved(area->send(SCI_GETRECTANGULARSELECTIONANCHOR)), area->send(SCI_GETRECTANGULARSELECTIONANCHORVIRTUALSPACE)});
    } else {
        for (sptr_t selection = 0; selection < count; ++selection)
            selections.push_back({moved(area->send(SCI_GETSELECTIONNCARET, number(selection))), area->send(SCI_GETSELECTIONNCARETVIRTUALSPACE, number(selection)),
                                  moved(area->send(SCI_GETSELECTIONNANCHOR, number(selection))), area->send(SCI_GETSELECTIONNANCHORVIRTUALSPACE, number(selection))});
    }
    const sptr_t main = area->send(SCI_GETMAINSELECTION);

    area->send(SCI_BEGINUNDOACTION);
    for (auto change = changes.rbegin(); change != changes.rend(); ++change)
        replaceChanged(area, change->start, change->old, change->now);
    area->send(SCI_ENDUNDOACTION);

    if (isColumns) {
        area->send(SCI_SETRECTANGULARSELECTIONANCHOR, number(selections[0].anchor));
        area->send(SCI_SETRECTANGULARSELECTIONANCHORVIRTUALSPACE, number(selections[0].anchorBeyond));
        area->send(SCI_SETRECTANGULARSELECTIONCARET, number(selections[0].caret));
        area->send(SCI_SETRECTANGULARSELECTIONCARETVIRTUALSPACE, number(selections[0].caretBeyond));
        return;
    }
    for (std::size_t selection = 0; selection < selections.size(); ++selection) {
        const Selection &each = selections[selection];
        area->send(selection == 0 ? SCI_SETSELECTION : SCI_ADDSELECTION, number(each.caret), each.anchor);
        area->send(SCI_SETSELECTIONNCARETVIRTUALSPACE, selection, each.caretBeyond);
        area->send(SCI_SETSELECTIONNANCHORVIRTUALSPACE, selection, each.anchorBeyond);
    }
    area->send(SCI_SETMAINSELECTION, number(main));
}

} // namespace letter_case

} // namespace chrono_text
