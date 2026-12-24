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

#include "documents/line_spacing.h"
#include "editor_themes/text_theme.h"

#include <QString>

#include <optional>

class QSettings;

// --- Version ------------------------------------------------------------
// text_font.h 1.3.179

// --- Version history ----------------------------------------------------
// v1.3.179: completed: what normal text lacks is that of Preferences, before the values for all styles
// v1.2.162: Comment: the window is called Preferences
// v1.2.160: Files with clear names and places
// v1.0.148: Line spacing in place of line height; ThemeValues and ofTheme
// v0.2.116: Cascadia Mono at first; a font of the theme that is missing becomes that of Settings; whether the lists show only monospaced fonts
// v0.2.115: Initial release

namespace chrono_text {

// Preferences › Text area › Theme: the font, size and line spacing of the text, and whether a theme may have its own.
struct TextFont {
    QString family = QStringLiteral("Cascadia Mono");  // it comes with the program
    int size = 10;  // points, as Default Style of the themes that come with the program
    int lineSpacing = line_spacing::least;  // pixels at the normal zoom
    bool themesDecide = true;

    bool operator==(const TextFont &) const = default;
};

namespace text_font {

// A value that is missing or out of its limits is the first one.
TextFont kept(const QSettings *settings);
void keep(QSettings &settings, const TextFont &font);
// Whether the lists of fonts show only those that are monospaced (at first they do).
bool onlyMonospaced(const QSettings *settings);
void keepOnlyMonospaced(QSettings &settings, bool isOn);
// What Default Style lacks is taken from here. This comes before the values for all styles, which leave the line numbers those of Default Style.
TextTheme completed(TextTheme theme, const TextFont &font);
// Themes decide: a font that isn't on this computer becomes this one. Else every style has this font and size, and the text this line spacing; the rest stays the theme's.
TextTheme applied(TextTheme theme, const TextFont &font);

// What the Default Style of a theme sets itself, and so wins over Settings while themes decide; empty where Settings
// counts. A font that isn't on this computer is not set: Settings' font is used in its place.
struct ThemeValues {
    std::optional<QString> family;
    std::optional<int> size;
    std::optional<int> lineSpacing;
};
ThemeValues ofTheme(const TextTheme &theme);

} // namespace text_font

} // namespace chrono_text
