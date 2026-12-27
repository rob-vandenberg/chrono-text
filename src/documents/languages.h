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
#include <optional>
#include <vector>

// --- Version ------------------------------------------------------------
// languages.h 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Knows the languages of the user
// v0.2.76: Comments, inserting, clipboard, On Selection, Paste Special and Read-Only
// v0.1.65: Markdown, Dart, Zig and F#
// v0.1.64: The name of a language as the program shows it
// v0.1.63: The user's own keywords and extensions
// v0.1.57: The extensions of a language, the own ones of the theme too
// v0.1.43: The indentation langs.xml gives a language
// v0.0.22: The user's own extensions come first
// v0.0.20: The keyword lists
// v0.0.16: Initial release

namespace chrono_text {

// A built-in language: its text in the Language menu, its key in langs.xml, and its long name in the status bar.
struct LanguageInfo {
    const char *menuText;
    QString name;
    const char *longName;
};

namespace languages {

inline const QString normal = QStringLiteral("normal");

// Every language of the Language menu, None (Normal Text) first.
const std::vector<LanguageInfo> &all();
// The language with this key; null when there is none.
const LanguageInfo *find(const QString &name);
// Whether there is a language with this key, of the program or of the user (language_key.h).
bool exists(const QString &name);

// Its name as the Language menu shows it, also that of the JavaScript inside HTML, which has no place in the menu.
QString shownName(const QString &name);
// The status bar's long name, translated; Normal Text's for an unknown key.
QString longName(const QString &name);

// What makes a comment of the text behind it or between the two; empty where the language has none.
struct CommentSigns {
    QString line;
    QString start;
    QString end;
};

// A language and its extensions, in the order of langs.xml.
struct Extensions {
    QString name;
    QStringList extensions;
    // The keyword lists by their names (instre1, type1, substyle1 and so on).
    std::map<QString, QString> keywords;
    // The attribute tabSettings: the size of an indent, plus 128 when it is made of spaces; none when it has none.
    std::optional<int> tabSettings = std::nullopt;
    CommentSigns comments = {};
};
// The languages of langs.xml: the user's own copy in the settings folder when it has any, else the shipped one. Those of
// more_langs.xml that it doesn't have come after them.
const std::vector<Extensions> &extensionsFromFile();
// The languages of one langs.xml file; empty when it cannot be read.
std::vector<Extensions> readExtensions(const QString &file);

CommentSigns commentsOf(const QString &language);

// The words of one keyword list of a language in langs.xml; empty when it has none.
QString keywords(const QString &language, const QString &list);

// The user's own extra extensions per language, from the theme in use; they come first in recognition.
void setOwnExtensions(std::vector<Extensions> extensions);

// Every extension of a language: those of langs.xml, then those the theme adds, then the user's own.
QStringList extensionsOf(const QString &name);

// The language of a file, recognised by the user's own extensions, then its extension, its name, then its first line
// (description 02b section 3).
QString recognise(const QString &path, const QByteArray &text);

} // namespace languages

} // namespace chrono_text
