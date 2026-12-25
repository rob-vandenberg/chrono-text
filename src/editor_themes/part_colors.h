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

#include <optional>

// --- Version ------------------------------------------------------------
// part_colors.h 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: High-contrast light and dark, borders in themes
// v1.2.164: No color of the text stands in the code: it comes from the root editor themes
// v1.2.160: Files with clear names and places
// v1.2.155: A color that no layer of the theme has is off
// v1.0.142: A margin without a background of its own has that of the margin in the program's own theme
// v0.2.101: Initial release

namespace chrono_text {

struct TextTheme;
struct ThemeStyle;

// What a color of the theme is when its tick box is off: what is behind a background, the color that letters have without their own, and the
// standard color of what must be seen.
namespace part_colors {

enum Kind { Text = 1, Background = 2, Border = 4 };  // the first two are the bits of a style's counted colours

// No layer of the theme has the color.
bool isOff(const ThemeStyle &style, Kind kind);
bool isOff(const TextTheme &theme, const QString &name, Kind kind);

// The color of the program's own light or dark theme, whichever fits the background: for the selection, the carets and the vertical edge.
QColor standard(const TextTheme &theme, const QString &name, Kind kind);

// Whether text is dark: its background is darker than its letters. Which of the program's own themes fits it.
bool isDark(const QColor &background, const QColor &text);
// The color of a part in the root theme of the program, the dark or the light one, whichever fits the text.
QColor ofRoot(const TextTheme &theme, const QString &name, Kind kind);

// What a margin (line numbers, bookmarks, change history, folding) shows without a background of its own: the background
// of that margin in the program's own theme that fits the text (isDark), or the text background where that theme has
// none. The fold margin's second color (Text), also a background, the same way.
QColor marginBackground(const QString &margin, const QColor &textBackground, const QColor &textColor, Kind kind = Background);

// What shows in place of the color of a global style when that is off; none when it isn't the same everywhere.
std::optional<QColor> without(const TextTheme &theme, const QString &name, Kind kind);

} // namespace part_colors

} // namespace chrono_text
