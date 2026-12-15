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

#include <QColor>
#include <QString>
#include <QStringList>

#include <optional>
#include <vector>

// --- Version ------------------------------------------------------------
// text_theme.h 0.0.32

// --- Version history ----------------------------------------------------
// v0.0.32: The list of themes
// v0.0.19: Initial release

namespace chrono_text {

// One style of a theme file: a <WordsStyle> of a language or a global <WidgetStyle> (description 03 section 2).
struct ThemeStyle {
    QString name;
    int id = 0;
    // A colour that does not count (colorStyle, or no attribute) is empty: the Default Style's colour stays.
    std::optional<QColor> foreground;
    std::optional<QColor> background;
    // Empty: the Default Style's font.
    QString fontName;
    // Bits 1 bold, 2 italic, 4 underline; empty: the Default Style's.
    std::optional<int> fontStyle;
    // In points; empty: the Default Style's size.
    std::optional<int> fontSize;
    // The langs.xml list the style belongs to, and the user's own extra words for it.
    QString keywordClass;
    QString extraWords;
};

// The styles of one language in a theme.
struct LexerTheme {
    QString name;
    QString description;
    // The user's own extra extensions, which come first when a file's language is recognised.
    QStringList extensions;
    std::vector<ThemeStyle> styles;
};

// A theme file: the colours and fonts of the text area.
struct TextTheme {
    std::vector<LexerTheme> lexers;
    std::vector<ThemeStyle> globals;

    // The styles of a language; null when the theme has none.
    const LexerTheme *lexer(const QString &name) const;
    // A global style by its name; null when the theme has none.
    const ThemeStyle *global(const QString &name) const;
};

namespace text_themes {

inline const QString lightDefault = QStringLiteral("stylers.xml");
inline const QString darkDefault = QStringLiteral("DarkModeDefault.xml");

// Reads one theme file; empty when it cannot be read.
std::optional<TextTheme> read(const QString &file);
// Where a theme of this name is found: the user's own file first (stylers.xml in the program's settings folder,
// other themes in its themes folder), then the shipped one; empty when there is none.
QString find(const QString &name);
// The theme of this name, found and read; the shipped theme `otherwise` when that fails.
TextTheme load(const QString &name, const QString &otherwise = lightDefault);
// Every theme there is, shipped or the user's own, by the name of its file: the default theme first, then in the order
// of the names.
QStringList names();
// A theme's name as it is shown: its file's without ".xml"; the default theme is "Default".
QString shownName(const QString &name);

} // namespace text_themes

} // namespace chrono_text
