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

#pragma once

#include <QString>
#include <QStringList>

#include <map>
#include <vector>

// --- Version ------------------------------------------------------------
// own_words.h 0.1.63

// --- Version history ----------------------------------------------------
// v0.1.63: Initial release

namespace chrono_text {

// The user's own file extensions and keywords per language: settings of the program, which count with every theme, beside those of langs.xml
// and of the theme in use.
namespace own_words {

struct Extension {
    QString extension;  // small letters, without a dot
    QString language;   // its key
    bool operator==(const Extension &) const = default;
};
// In the order in which the user added them: of the same extension the last one counts.
using Extensions = std::vector<Extension>;
// For each language, for each of its lists, the words as the user typed them.
using Keywords = std::map<QString, std::map<QString, QString>>;

// The extensions in what the user typed: separated by spaces, commas or semicolons, without dots and other signs no extension has.
QStringList typedExtensions(const QString &text);
QStringList extensionsOf(const Extensions &extensions, const QString &language);
// Gives a language these extensions: what is new comes last.
void setExtensions(Extensions &extensions, const QString &language, const QStringList &its);
// The language that has this extension; empty when none has.
QString languageOf(const Extensions &extensions, const QString &extension);
// Keeps the words of a list; empty ones leave nothing.
void setKeywords(Keywords &keywords, const QString &language, const QString &list, const QString &words);
QString keywordsOf(const Keywords &keywords, const QString &language, const QString &list);

// The lists of words that the user can add to: those that color the text of this language.
QStringList listsOf(const QString &language);

// What the program uses now.
const Extensions &extensionsInUse();
void useExtensions(Extensions extensions);
const Keywords &keywordsInUse();
void useKeywords(Keywords keywords);
// The words in use for a list of a lexer. Where a language makes no difference between capitals and small letters, its lexer knows words in
// small letters only; those are added.
QString wordsForLexer(const QString &language, const QString &list);

} // namespace own_words

} // namespace chrono_text
