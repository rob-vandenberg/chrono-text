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
// text_theme.h 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: User Defined Languages
// v1.3.186: Every part of the text area can differ per language; borders
// v1.2.160: Files with clear names and places
// v1.2.155: Themes are JSON files with layers; a theme says whether it is dark
// v1.0.148: lineSpacing in place of lineHeight
// v0.2.123: The new default themes, Chrono Light and Chrono Dark
// v0.2.114: The height of the lines
// v0.2.98: What a theme gives no color has that of normal text
// v0.1.65: Languages whose styles are derived
// v0.1.58: The values as the file has them, for the page Styles; the own copies
// v0.0.32: The list of themes
// v0.0.19: Initial release

namespace chrono_text {

// One style of a theme file: a <WordsStyle> of a language or a global <WidgetStyle> (description 03 section 2).
struct ThemeStyle {
    QString name;
    int id = 0;
    // The colours as the file has them, and which of them count (colorStyle): 1 the foreground, 2 the background, 3 both.
    std::optional<QColor> writtenForeground;
    std::optional<QColor> writtenBackground;
    int countedColours = 3;
    // A colour that does not count (colorStyle, or no attribute) is empty: the Default Style's colour stays.
    std::optional<QColor> foreground;
    std::optional<QColor> background;
    // The color of its frame; empty: none. Only this program's themes have it.
    std::optional<QColor> border;
    // Whether the file gives it a font, be it an empty one; the named colours have none.
    bool hasFont = false;
    // Empty: the Default Style's font.
    QString fontName;
    // Bits 1 bold, 2 italic, 4 underline; empty: the Default Style's.
    std::optional<int> fontStyle;
    // In points; empty: the Default Style's size.
    std::optional<int> fontSize;
    // The langs.xml list the style belongs to, and the user's own extra words for it.
    QString keywordClass;
    QString extraWords;
    // Only of the Default Style, and only in this program's themes: the room between the lines, line_spacing. Empty: none.
    std::optional<int> lineSpacing;
    // The font is that of the root theme of the program: a computer without it has the program's own font in its place.
    bool hasFontOfProgram = false;

    bool operator==(const ThemeStyle &) const = default;
    // Sets foreground and background again after a change of the written ones.
    void countColours();
};

// The styles of one language in a theme.
struct LexerTheme {
    QString name;
    QString description;
    // The user's own extra extensions, which come first when a file's language is recognised.
    QStringList extensions;
    std::vector<ThemeStyle> styles;
    // The global styles that differ for this language, complete.
    std::vector<ThemeStyle> globals;
    bool hasSelectionText = false;  // the text color of what is selected is its own
    // The theme file doesn't have the language: its styles come from those of others (derived_styles.h).
    bool isDerived = false;

    bool operator==(const LexerTheme &) const = default;
};

// A theme file: the colours and fonts of the text area.
struct TextTheme {
    std::vector<LexerTheme> lexers;
    std::vector<ThemeStyle> globals;
    bool isDark = false;  // for the dark mode
    bool hasSelectionText = false;  // selected text has the color of the theme, whatever Preferences says

    // The styles of a language; null when the theme has none. One of the user has the standard colors when the theme says nothing about it.
    const LexerTheme *lexer(const QString &name) const;
    // A global style by its name; null when the theme has none.
    const ThemeStyle *global(const QString &name) const;
    // The theme as a text in that language shows it: its own global styles in the place of those of all languages.
    TextTheme of(const QString &language) const;

    // The colours of normal text, and those of a global style. A style that the theme doesn't have, or whose colour is
    // switched off, has the colour of normal text: never one of the text area's own, of the desktop or of another theme.
    QColor normalText() const;
    QColor normalBackground() const;
    QColor textOf(const QString &name) const;
    QColor backgroundOf(const QString &name) const;
    // The color of the frame of a global style; nothing when it has none.
    std::optional<QColor> borderOf(const QString &name) const;
    // Of the whole text: the room between the lines, line_spacing.
    int lineSpacing() const;
    bool operator==(const TextTheme &) const = default;
};

namespace text_themes {

inline const QString lightDefault = QStringLiteral("chrono-light.json");
inline const QString darkDefault = QStringLiteral("chrono-dark.json");
inline const QString highContrastLightDefault = QStringLiteral("chrono-high-contrast-light.json");
inline const QString highContrastDarkDefault = QStringLiteral("chrono-high-contrast.json");

// The theme a saved setting names: the defaults of before 0.2.123 are the new defaults, and a file of before 1.2.155 is now a JSON file.
QString savedName(const QString &name);
// The theme file a settings file names: the default themes of before 0.2.123 are now the classic ones, and a file of before 1.2.155 is a
// JSON file.
QString renamedFile(const QString &name);

// Reads one theme file, one of this program or one of the reference program; empty when it cannot be read.
std::optional<TextTheme> read(const QString &file);
// The text of a theme file of the reference program.
std::optional<TextTheme> parse(const QByteArray &text);
// The file of the user's own theme of this name, whether it exists or not, in the themes folder of the program's settings.
QString ownFile(const QString &name);
// The shipped file of this name, whether it exists or not.
QString shippedFile(const QString &name);
// The user's own files that have the name of a shipped theme, also those of before 1.2.155: the changes to the themes.
QStringList changedShipped();
// Where a theme of this name is found: the user's own file first, then the shipped one; empty when there is none.
QString find(const QString &name);
// The theme of this name, found and read; the shipped theme `otherwise` when that fails.
TextTheme load(const QString &name, const QString &otherwise = lightDefault);
// Every theme there is, shipped or the user's own, by the name of its file: the default theme first, then in the order
// of the names.
QStringList names();
// Those for the dark or for the light mode, the default theme of that mode first.
QStringList names(bool isDark);
// A theme's name as it is shown: its file's without ".json"; the four themes of the program have their own name.
QString shownName(const QString &name);

} // namespace text_themes

} // namespace chrono_text
