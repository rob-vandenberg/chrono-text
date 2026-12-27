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


#include "theme_editor/user_language_sample.h"

#include "user_languages/language_fields.h"
#include "user_languages/user_language.h"

#include <QStringList>

// --- Version ------------------------------------------------------------
// user_language_sample.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

namespace chrono_text {

namespace {

using List = UserLanguage::List;

constexpr int mostWords = 4;  // of one list
const QString endOfLine = QStringLiteral("EOL");
const QString indent = QStringLiteral("    ");

// The first words of a list, as they stand in a text.
QStringList wordsIn(const QStringList &entries)
{
    QStringList words;
    for (const QString &entry : entries) {
        const QStringList alternatives = language_fields::alternativesOf(entry);
        if (!alternatives.isEmpty() && !alternatives.constFirst().isEmpty() && alternatives.constFirst() != endOfLine)
            words.append(alternatives.constFirst());
        if (words.size() == mostWords)
            break;
    }
    return words;
}

QStringList wordsIn(const QString &list)
{
    return wordsIn(language_fields::entriesIn(list));
}

QString firstOf(const QStringList &entries)
{
    return wordsIn(entries).value(0);
}

// A few lines that can be folded; nothing without the word that opens them.
void addFolding(QStringList &lines, const UserLanguage &language, List open, const QString &inside)
{
    const auto word = [&](int place) { return firstOf(language_fields::entriesIn(language.lists[static_cast<List>(open + place)])); };
    if (word(0).isEmpty())
        return;
    lines += {word(0), indent + inside};
    if (!word(1).isEmpty())
        lines += {word(1), indent + inside};
    if (!word(2).isEmpty())
        lines += word(2);
}

} // namespace

QByteArray user_language_sample::textOf(const UserLanguage &language)
{
    // Nothing else is on the first line, which the caret and the selection show.
    QStringList lines{QStringLiteral("Normal \u27E6text\u27E7\u2038")};
    const auto comments = language_fields::fieldsIn(language.lists[List::Comments], language_fields::commentFields);
    const auto comment = [&comments](int field) { return firstOf(comments[static_cast<std::size_t>(field)]); };
    const QString words = QStringLiteral(" A comment ");
    if (!comment(language_fields::lineCommentOpen).isEmpty())
        lines += (comment(language_fields::lineCommentOpen) + words + comment(language_fields::lineCommentClose)).trimmed();
    if (!comment(language_fields::commentOpen).isEmpty() && !comment(language_fields::commentClose).isEmpty())
        lines += comment(language_fields::commentOpen) + words + comment(language_fields::commentClose);
    for (int group = 0; group < UserLanguage::groups; ++group) {
        QStringList keywords = wordsIn(language.lists[static_cast<List>(List::FirstKeywords + group)]);
        if (language.hasPrefixMode[static_cast<std::size_t>(group)]) {
            for (QString &each : keywords)
                each += QStringLiteral("name");
        }
        if (!keywords.isEmpty())
            lines += keywords.join(QLatin1Char(' '));
    }
    QString numbers = QStringLiteral("12 345");
    if (const QString prefix = firstOf(language_fields::entriesIn(language.lists[List::Prefixes2])); !prefix.isEmpty())
        numbers += QLatin1Char(' ') + prefix + QStringLiteral("10");
    lines += numbers;
    QString operators;
    for (const List list : {List::Operators1, List::Operators2}) {
        for (const QString &each : wordsIn(language.lists[list]))
            operators += QLatin1Char(' ') + each + QStringLiteral(" 1");
    }
    if (!operators.isEmpty())
        lines += QLatin1Char('1') + operators;
    const auto delimiters = language_fields::fieldsIn(language.lists[List::Delimiters], language_fields::delimiterFields);
    constexpr std::size_t fields = 3;
    for (std::size_t index = 0; index < UserLanguage::delimiters; ++index) {
        if (const QString open = firstOf(delimiters[fields * index]); !open.isEmpty())
            lines += open + QStringLiteral("some text") + firstOf(delimiters[fields * index + 2]);
    }
    addFolding(lines, language, List::Code1Open, QStringLiteral("some text"));
    addFolding(lines, language, List::Code2Open, QStringLiteral("some text"));
    addFolding(lines, language, List::CommentOpen, QStringLiteral("some text"));
    return lines.join(QLatin1Char('\n')).toUtf8();
}

} // namespace chrono_text
