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


#include "user_languages/language_rules.h"

#include "user_languages/language_fields.h"

#include <QStringList>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// language_rules.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

namespace chrono_text {

namespace {

const QString lineEnd = QStringLiteral("EOL");

unsigned char firstByte(const std::string &text)
{
    return static_cast<unsigned char>(text.front());
}

void addStarts(std::bitset<256> &starts, const LanguageRules::Pieces &pieces)
{
    for (const LanguageRules::Piece &piece : pieces) {
        if (piece.isLineEnd) {
            starts.set('\r');
            starts.set('\n');
        } else {
            starts.set(firstByte(piece.text));
        }
    }
}

QStringList wordsIn(const QString &list)
{
    QStringList words;
    QString word;
    for (const QChar character : list + QLatin1Char(' ')) {
        if (character.unicode() > 32)
            word += character;
        else if (!word.isEmpty())
            words.append(std::exchange(word, {}));
    }
    return words;
}

// "((" at the very begin and "))" at the very end say nothing here; elsewhere they are part of a word.
QString withoutBrackets(const QString &list)
{
    QString words = list.trimmed();
    if (words.startsWith(QLatin1String("((")))
        words.remove(0, 2);
    if (words.endsWith(QLatin1String("))")))
        words.chop(2);
    return words;
}

struct Maker {
    const LanguageRules &rules;

    std::string written(const QString &text) const
    {
        const QByteArray bytes = text.toUtf8();
        return rules.folded(std::string_view(bytes.constData(), static_cast<std::size_t>(bytes.size())));
    }

    LanguageRules::Pieces pieces(const QStringList &texts, bool hasLineEnd) const
    {
        LanguageRules::Pieces made;
        for (const QString &text : texts) {
            if (hasLineEnd && text == lineEnd)
                made.push_back({{}, true});
            else if (!text.isEmpty())
                made.push_back({written(text), false});
        }
        return made;
    }

    // The texts of an entry; "EOL" is the end of a line only inside "((  ))".
    LanguageRules::Pieces ofEntry(const QString &entry) const { return pieces(language_fields::alternativesOf(entry), entry.startsWith(QLatin1String("(("))); }

    LanguageRules::Pair pair(const std::vector<QStringList> &fields, int open, int escape, int close) const
    {
        const auto entry = [&fields](int field, qsizetype index) { return field < 0 ? QString() : fields[static_cast<std::size_t>(field)].value(index); };
        LanguageRules::Pair made;
        for (qsizetype index = 0; index < fields[static_cast<std::size_t>(open)].size(); ++index) {
            made.entries.push_back({ofEntry(entry(open, index)), ofEntry(entry(escape, index)), ofEntry(entry(close, index))});
            addStarts(made.starts, made.entries.back().open);
        }
        return made;
    }

    // One keyword: a word, or "several words" in quotes.
    static std::vector<std::pair<QString, bool>> wordsOf(const QString &list, qsizetype &at)
    {
        const auto isSpace = [](QChar character) { return character.unicode() >= 1 && character.unicode() <= 32; };
        std::vector<std::pair<QString, bool>> words;
        const QChar quote = list[at];
        const bool isQuoted = quote == QLatin1Char('"') || quote == QLatin1Char('\'');
        if (isQuoted)
            ++at;
        QString word;
        const auto finish = [&] {
            if (!word.isEmpty())
                words.emplace_back(std::exchange(word, {}), quote == QLatin1Char('"'));
        };
        for (; at < list.size(); ++at) {
            const QChar character = list[at];
            const QChar next = at + 1 < list.size() ? list[at + 1] : QChar();
            if (character == QLatin1Char('\\') && (next == QLatin1Char('"') || next == QLatin1Char('\'') || next == QLatin1Char('\\'))) {
                word += next;
                ++at;
            } else if (isQuoted && character == quote) {
                ++at;
                break;
            } else if (isSpace(character)) {
                finish();
                if (!isQuoted)
                    break;
            } else {
                word += character;
            }
        }
        finish();
        return words;
    }

    LanguageRules::Words words(const QString &list, bool hasPrefixMode = false) const
    {
        LanguageRules::Words made;
        made.hasPrefixMode = hasPrefixMode;
        for (qsizetype at = 0; at < list.size();) {
            if (list[at].unicode() <= 32) {
                ++at;
                continue;
            }
            const std::vector<std::pair<QString, bool>> parts = wordsOf(list, at);
            if (parts.empty())
                continue;
            if (parts.size() == 1) {
                made.longest = std::max(made.longest, made.single.insert(written(parts.front().first)).first->size());
                continue;
            }
            LanguageRules::Words::Phrase phrase;
            for (std::size_t index = 1; index < parts.size(); ++index) {
                phrase.next.push_back({written(parts[index].first), parts[index].second});
                phrase.size += phrase.next.back().text.size() + 1;
            }
            made.phrases[written(parts.front().first)].push_back(std::move(phrase));
        }
        for (auto &[first, phrases] : made.phrases)
            std::stable_sort(phrases.begin(), phrases.end(), [](const auto &one, const auto &other) { return one.size > other.size; });
        return made;
    }
};

} // namespace

LanguageRules::LanguageRules(const UserLanguage &language)
    : ignoresCase(language.ignoresCase)
    , foldsComments(language.foldsComments)
    , foldsEmptyLines(language.foldsEmptyLines)
    , linePlace(language.linePlace)
    , nesting(language.nesting)
{
    using namespace language_fields;
    const Maker make{*this};
    const auto pieces = [&](UserLanguage::List list) { return make.pieces(wordsIn(language.lists[list]), false); };
    const auto piecesOfGroup = [&](UserLanguage::List list) { return make.pieces(wordsIn(withoutBrackets(language.lists[list])), true); };
    const std::vector<QStringList> comments = fieldsIn(language.lists[UserLanguage::Comments], commentFields);
    comment = make.pair(comments, commentOpen, -1, commentClose);
    lineComment = make.pair(comments, lineCommentOpen, lineCommentContinue, lineCommentClose);
    const std::vector<QStringList> fields = fieldsIn(language.lists[UserLanguage::Delimiters], delimiterFields);
    for (std::size_t index = 0; index < delimiters.size(); ++index) {
        const int first = 3 * static_cast<int>(index);
        delimiters[index] = make.pair(fields, first, first + 1, first + 2);
    }
    operators1 = piecesOfGroup(UserLanguage::Operators1);
    addStarts(operatorStarts, operators1);
    code1 = {piecesOfGroup(UserLanguage::Code1Open), piecesOfGroup(UserLanguage::Code1Middle), piecesOfGroup(UserLanguage::Code1Close), {}};
    for (const Pieces &each : {code1.open, code1.middle, code1.close})
        addStarts(code1.starts, each);
    const auto words = [&](std::size_t list) { return make.words(language.lists[list]); };
    operators2 = words(UserLanguage::Operators2);
    code2 = {words(UserLanguage::Code2Open), words(UserLanguage::Code2Middle), words(UserLanguage::Code2Close)};
    inComment = {words(UserLanguage::CommentOpen), words(UserLanguage::CommentMiddle), words(UserLanguage::CommentClose)};
    for (std::size_t group = 0; group < keywords.size(); ++group)
        keywords[group] = make.words(language.lists[UserLanguage::FirstKeywords + group], language.hasPrefixMode[group]);
    numbers = {pieces(UserLanguage::Prefixes1), pieces(UserLanguage::Prefixes2), pieces(UserLanguage::Extras1), pieces(UserLanguage::Extras2),
               pieces(UserLanguage::Suffixes1), pieces(UserLanguage::Suffixes2), pieces(UserLanguage::Range),
               language.decimalSeparator != UserLanguage::Comma, language.decimalSeparator != UserLanguage::Dot};

    phraseEnds = operatorStarts | code1.starts;
    for (const Pair *each : {&comment, &lineComment}) {
        for (const Pair::Entry &entry : each->entries) {
            for (const Pieces &some : {entry.open, entry.escape, entry.close})
                addStarts(phraseEnds, some);
        }
    }
    numberEnds = phraseEnds;
    for (std::size_t index = 0; index < delimiters.size(); ++index) {
        for (const Pair::Entry &entry : delimiters[index].entries) {
            addStarts(phraseEnds, entry.close);
            if (index < 3)  // only those of the first three
                addStarts(numberEnds, entry.close);
        }
    }
}

std::string LanguageRules::folded(std::string_view text) const
{
    if (!ignoresCase)
        return std::string(text);
    if (std::all_of(text.begin(), text.end(), [](char each) { return static_cast<unsigned char>(each) < 0x80; })) {
        std::string lower(text);
        std::transform(lower.begin(), lower.end(), lower.begin(), [](char each) { return each >= 'A' && each <= 'Z' ? static_cast<char>(each - 'A' + 'a') : each; });
        return lower;
    }
    return QString::fromUtf8(text.data(), static_cast<qsizetype>(text.size())).toCaseFolded().toUtf8().toStdString();
}

} // namespace chrono_text
