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

#include "completion/suggestions.h"

#include "completion/function_call.h"

#include <Scintilla.h>

#include <algorithm>

// --- Version ------------------------------------------------------------
// suggestions.cpp 0.2.79

// --- Version history ----------------------------------------------------
// v0.2.79: Initial release

namespace chrono_text {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;

// What stands before the caret on its line, as far as it can belong to a name.
QString textBefore(ScintillaEditBase *area, sptr_t caret)
{
    constexpr sptr_t longest = 400;
    const sptr_t line = area->send(SCI_POSITIONFROMLINE, static_cast<uptr_t>(area->send(SCI_LINEFROMPOSITION, static_cast<uptr_t>(caret))));
    const sptr_t from = std::max(line, caret - longest);
    return QString::fromUtf8(reinterpret_cast<const char *>(area->send(SCI_GETRANGEPOINTER, static_cast<uptr_t>(from), caret - from)), caret - from);
}

bool isWordSign(const WordCharacters &characters, QChar sign)
{
    return sign.isSurrogate() || characters.has(sign.unicode());
}

// The longest end of the text with which a known name begins, such as "#inc" or "System.Con"; else the typed word.
QString knownBeginning(const QString &before, const QString &word, const KnownWords &known, const WordCharacters &characters)
{
    const qsizetype wordStart = before.size() - word.size();
    qsizetype start = wordStart;
    while (start > 0 && !before[start - 1].isSpace())
        --start;
    for (; start < wordStart; ++start) {
        const bool isInsideWord = start > 0 && isWordSign(characters, before[start - 1]) && isWordSign(characters, before[start]);
        if (!isInsideWord && known.hasBeginning(before.mid(start)))
            return before.mid(start);
    }
    return word;
}

} // namespace

const QStringList &SuggestionMaker::wordsFor(ScintillaEditBase *area, std::ptrdiff_t start, const WordQuery &query)
{
    const Qt::CaseSensitivity capitals = query.ignoresCase ? Qt::CaseInsensitive : Qt::CaseSensitive;
    const bool isNarrower = m_area == area && m_start == start && !m_found.isCut && m_query.ignoresCase == query.ignoresCase
                            && m_query.ignoresNumbers == query.ignoresNumbers && query.beginning.startsWith(m_query.beginning, capitals);
    if (!isNarrower) {
        m_found = wordsOfText(area, query);
        std::sort(m_found.words.begin(), m_found.words.end());
        m_area = area;
        m_start = start;
        m_query = query;
    }
    return m_found.words;
}

Suggestions SuggestionMaker::make(ScintillaEditBase *area, const KnownWords &known, const CompletionRules &rules, const Wanted &wanted)
{
    const sptr_t caret = area->send(SCI_GETCURRENTPOS);
    const QString before = textBefore(area, caret);
    const WordCharacters characters(area);
    qsizetype wordStart = before.size();
    while (wordStart > 0 && isWordSign(characters, before[wordStart - 1]))
        --wordStart;
    const QString word = before.mid(wordStart);
    const bool isNumber = !word.isEmpty() && word.front().isDigit();
    const auto startOf = [caret](const QString &typed) { return caret - typed.toUtf8().size(); };
    // While typing only a name opens the list: never a sign alone, such as "=".
    const auto mayShow = [&](const QString &typed) {
        return typed.size() >= wanted.fromCharacter && (!wanted.isWhileTyping || (!word.isEmpty() && !(isNumber && rules.ignoresNumbers)));
    };

    Suggestions result;
    const QString beginning = wanted.kind == CompletionRules::Kind::Words ? word : knownBeginning(before, word, known, characters);
    const bool hasFunctions = wanted.kind != CompletionRules::Kind::Words && !known.words.empty() && mayShow(beginning)
                              && (beginning.isEmpty() || known.hasBeginning(beginning)) && !isCommentOrText(area, caret - 1);
    if (hasFunctions) {
        const sptr_t start = startOf(beginning);
        for (const KnownWord &each : known.words) {
            if (!rules.hasShortList || known.beginsWith(each.name, beginning))
                result.all.push_back({each.name, each.isFunction ? Suggestion::Kind::Function : Suggestion::Kind::Word, start});
        }
    }
    if (wanted.kind != CompletionRules::Kind::Functions && !word.isEmpty() && mayShow(word)) {
        const sptr_t start = startOf(word);
        const auto names = static_cast<std::ptrdiff_t>(result.all.size());
        for (const QString &each : wordsFor(area, start, {word, known.ignoresCase, rules.ignoresNumbers})) {
            if (!known.beginsWith(each, word))
                continue;
            const KnownWord *same = hasFunctions && beginning == word ? known.find(each) : nullptr;
            if (same == nullptr || same->name != each)
                result.all.push_back({each, Suggestion::Kind::Word, start});
        }
        const auto isBefore = [&known](const Suggestion &one, const Suggestion &other) { return known.compare(one.text, other.text) < 0; };
        std::sort(result.all.begin() + names, result.all.end(), isBefore);
        std::inplace_merge(result.all.begin(), result.all.begin() + names, result.all.end(), isBefore);
    }

    int firstFitting = -1;
    int same = -1;
    for (int row = 0; row < static_cast<int>(result.all.size()); ++row) {
        const Suggestion &each = result.all[static_cast<std::size_t>(row)];
        const QString &typed = each.start == startOf(word) ? word : beginning;
        if (!known.beginsWith(each.text, typed))
            continue;
        ++result.fitting;
        firstFitting = firstFitting < 0 ? row : firstFitting;
        result.isComplete = result.isComplete || each.text.size() == typed.size();
        same = each.text == typed ? row : same;
    }
    result.chosen = std::max(0, same >= 0 ? same : firstFitting);
    return result;
}

} // namespace chrono_text
