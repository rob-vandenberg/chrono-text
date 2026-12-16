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

#include "search_results/replace_in_text.h"

#include "documents/encodings.h"
#include "search/regular_expression.h"
#include "search_results/text_in_memory.h"

#include <limits>
#include <vector>

// --- Version ------------------------------------------------------------
// replace_in_text.cpp 0.2.74

// --- Version history ----------------------------------------------------
// v0.2.74: Initial release

namespace chrono_text {

namespace {

using text_search::Position;
using text_search::Range;

constexpr Position longestText = std::numeric_limits<int>::max();  // more doesn't fit in a text area

struct Change {
    Range match;
    Position textEnd = 0;  // of its new text in `texts`
};

struct Changes {
    std::vector<Change> all;
    QByteArray texts;  // the new texts, one after the other
};

Changes changesIn(const TextFile &file, const SearchOptions &options, const text_search::Query &query, const QByteArray &wordCharacters,
                  const std::atomic_bool &isUnwanted)
{
    Changes changes;
    const QByteArray &text = file.content.text;
    if (query.expression == nullptr) {
        const QByteArray replacement = text_search::replacementFor(options);
        TextInMemory(text, wordCharacters).findAll(query, {{0, text.size()}}, [&](const Range &match) {
            changes.texts += replacement;
            changes.all.push_back({match, changes.texts.size()});
            return changes.texts.size() <= longestText;
        }, &isUnwanted);
        return changes;
    }
    const std::u32string codes = options.replacement.toStdU32String();
    const text_search::TextPart whole{text.constData(), {0, text.size()}, text.size()};
    text_search::Manner manner{.until = text_search::patienceFor(text.size())};  // for all matches together
    Position from = 0;
    while (const auto match = query.expression->find(whole, {from, text.size()}, manner, &codes, &isUnwanted)) {
        if (isUnwanted || manner.until->hasExpired())
            throw text_search::TakesTooLong();
        changes.texts += match->replacement;
        changes.all.push_back({match->range, changes.texts.size()});
        if (changes.texts.size() > longestText)
            break;
        from = match->range.end;
        manner.mayBeEmptyAtStart = false;
    }
    return changes;
}

} // namespace

ReplacedText replaceInText(const TextFile &file, const SearchOptions &options, const text_search::Query &query, const QByteArray &wordCharacters,
                           const std::atomic_bool &isUnwanted)
{
    using Problem = ReplacedText::Problem;
    const auto failed = [](Problem problem) { return ReplacedText{.problem = problem, .replaced = 0, .bytes = {}}; };
    Changes changes;
    try {
        changes = changesIn(file, options, query, wordCharacters, isUnwanted);
    } catch (const text_search::TakesTooLong &) {
        return failed(isUnwanted ? Problem::Unwanted : Problem::TooLong);
    }
    if (isUnwanted)
        return failed(Problem::Unwanted);
    if (changes.all.empty())
        return {};
    const QString &encoding = file.content.encoding;
    const QByteArray &text = file.content.text;
    if (changes.texts.size() > longestText || text.size() + changes.texts.size() > longestText)
        return failed(Problem::TooLarge);
    if (!encodings::canHold(changes.texts, encoding))
        return failed(Problem::Encoding);

    // UTF-8 is held as it is in the file, right or wrong. Any other encoding is written back piece by piece, and the same pieces with the old texts
    // must give the old file: only then is the rest of the new file what it was.
    const bool isHeldAsItIs = encoding == encodings::utf8 || encoding == encodings::utf8Bom;
    const QByteArray mark = encodings::byteOrderMark(encoding);
    const auto written = [&](const QByteArray &part) {
        return isHeldAsItIs || part.isEmpty() ? part : encodings::fromUtf8(part, encoding).sliced(mark.size());
    };
    QByteArray before = mark;
    QByteArray after = mark;
    const auto keep = [&](Position start, Position end) {
        const QByteArray part = written(text.sliced(start, end - start));
        before += part;
        after += part;
    };
    Position from = 0;
    Position textStart = 0;
    for (const Change &change : changes.all) {
        keep(from, change.match.start);
        before += written(text.sliced(change.match.start, change.match.end - change.match.start));
        after += written(changes.texts.sliced(textStart, change.textEnd - textStart));
        from = change.match.end;
        textStart = change.textEnd;
    }
    keep(from, text.size());
    if (before != file.bytes)
        return failed(Problem::Bytes);
    return {.problem = Problem::None, .replaced = static_cast<qint64>(changes.all.size()), .bytes = std::move(after)};
}

} // namespace chrono_text
