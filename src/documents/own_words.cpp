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

#include "documents/own_words.h"

#include "documents/lexer_setup.h"

#include <QRegularExpression>

#include <algorithm>

// --- Version ------------------------------------------------------------
// own_words.cpp 0.1.64

// --- Version history ----------------------------------------------------
// v0.1.64: Of an own extension with a dot inside the last part counts
// v0.1.63: Initial release

namespace chrono_text {

namespace {

own_words::Extensions &usedExtensions()
{
    static own_words::Extensions extensions;
    return extensions;
}

own_words::Keywords &usedKeywords()
{
    static own_words::Keywords keywords;
    return keywords;
}

// The languages whose lexer compares in small letters.
const QStringList withoutCapitals{"ada", "asm", "autoit", "avs", "baanc", "batch", "blitzbasic", "cmake", "cobol", "css", "escript", "fcST", "forth", "fortran",
    "fortran77", "freebasic", "hollywood", "html", "inno", "kix", "mssql", "oscript", "pascal", "php", "powershell", "purebasic", "rebol", "sas", "spice", "sql",
    "vb", "vhdl"};

} // namespace

namespace own_words {

QStringList typedExtensions(const QString &text)
{
    static const QRegularExpression between(QStringLiteral("[\\s,;]+"));
    static const QRegularExpression unusable(QStringLiteral("[.*?()\\[\\]/\\\\]"));
    QStringList extensions;
    for (QString typed : text.toLower().split(between, Qt::SkipEmptyParts)) {
        // Of "html.erb" the last part counts, as it does in a file name.
        typed = typed.section(QLatin1Char('.'), -1, -1, QString::SectionSkipEmpty).remove(unusable);
        if (!typed.isEmpty() && !extensions.contains(typed))
            extensions.append(typed);
    }
    return extensions;
}

QStringList extensionsOf(const Extensions &extensions, const QString &language)
{
    QStringList its;
    for (const Extension &each : extensions) {
        if (each.language == language)
            its.append(each.extension);
    }
    return its;
}

void setExtensions(Extensions &extensions, const QString &language, const QStringList &its)
{
    std::erase_if(extensions, [&](const Extension &each) { return each.language == language && !its.contains(each.extension); });
    for (const QString &extension : its) {
        const Extension added{extension, language};
        if (std::find(extensions.begin(), extensions.end(), added) == extensions.end())
            extensions.push_back(added);
    }
}

QString languageOf(const Extensions &extensions, const QString &extension)
{
    const auto last = std::find_if(extensions.rbegin(), extensions.rend(), [&extension](const Extension &each) { return each.extension == extension; });
    return last == extensions.rend() ? QString() : last->language;
}

void setKeywords(Keywords &keywords, const QString &language, const QString &list, const QString &words)
{
    if (!words.trimmed().isEmpty()) {
        keywords[language][list] = words;
        return;
    }
    const auto its = keywords.find(language);
    if (its == keywords.end())
        return;
    its->second.erase(list);
    if (its->second.empty())
        keywords.erase(its);
}

QString keywordsOf(const Keywords &keywords, const QString &language, const QString &list)
{
    const auto its = keywords.find(language);
    if (its == keywords.end())
        return {};
    const auto words = its->second.find(list);
    return words == its->second.end() ? QString() : words->second;
}

QStringList listsOf(const QString &language)
{
    QStringList lists;
    const LexerSetup setup = lexerSetup(language);
    for (const KeywordSource &source : setup.keywords) {
        if (source.language == language)
            lists.append(source.list);
    }
    for (const SubstyleSource &source : setup.substyles) {
        if (source.language == language)
            lists.append(QStringList(source.lists.begin(), source.lists.end()));
    }
    return lists;
}

const Extensions &extensionsInUse()
{
    return usedExtensions();
}

void useExtensions(Extensions extensions)
{
    usedExtensions() = std::move(extensions);
}

const Keywords &keywordsInUse()
{
    return usedKeywords();
}

void useKeywords(Keywords keywords)
{
    usedKeywords() = std::move(keywords);
}

QString wordsForLexer(const QString &language, const QString &list)
{
    const QString words = keywordsOf(usedKeywords(), language, list).simplified();
    return withoutCapitals.contains(language) && words != words.toLower() ? words + QLatin1Char(' ') + words.toLower() : words;
}

} // namespace own_words

} // namespace chrono_text
