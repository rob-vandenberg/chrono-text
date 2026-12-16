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

#include "edit_commands/selected_text.h"

#include <QChar>
#include <QRandomGenerator>
#include <QString>

// --- Version ------------------------------------------------------------
// letter_case.cpp 0.2.76

// --- Version history ----------------------------------------------------
// v0.2.76: Comments, inserting, clipboard, On Selection, Paste Special and Read-Only
// v0.2.75: Initial release

namespace chrono_text {

namespace letter_case {

namespace {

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
            const Utf8Character character = characterAt(text, place);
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

} // namespace

void convert(ScintillaEditBase *area, To to)
{
    Converter converter(to);
    changeSelected(area, [&converter](const QByteArray &text, const QByteArray &before) {
        return converter.converted(text, !before.isEmpty() && isWordCharacter(characterAt(before, 0).code));
    });
}

} // namespace letter_case

} // namespace chrono_text
