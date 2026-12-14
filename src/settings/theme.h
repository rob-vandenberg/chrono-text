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
#include <QPalette>

// --- Version ------------------------------------------------------------
// theme.h 0.0.6

// --- Version history ----------------------------------------------------
// v0.0.6: Copied from Chrono IP Scanner 1.5.133

namespace chrono_text {

enum class Theme { System, Light, Dark };

QString themeName(Theme theme);
Theme themeFromName(const QString& name);

// What the choice comes to now. A system that does not say counts as light.
bool isDark(Theme theme);

// The program's own colours, the same in every Chrono program (APPLICATION-REQUIREMENTS.md, section 3.9.2), by
// name. Every colour the program draws comes from here.
enum class ThemeColour {
    Window,
    WindowText,
    Base,
    AlternateBase,
    Text,
    Placeholder,
    DisabledText,
    Button,
    ButtonTop,
    ButtonBottom,
    ButtonPressed,
    ButtonBorder,
    ButtonText,
    FieldBorder,
    ViewBorder,
    Frame,
    HeaderTop,
    HeaderBottom,
    HeaderBorder,
    Highlight,
    HighlightedText,
    Focus,
    TooltipBase,
    TooltipText,
    Link,
    LinkVisited,
    BrightText,
    Light,
    Midlight,
    Mid,
    Dark,
    Shadow,
    ScrollbarGroove,
    ScrollbarHandle,
    ScrollbarHandleHover,
    SliderGroove,
    SliderFill,
    SliderHandle,
    SliderTick,
    IndicatorBorder,
    IndicatorFill,
    IndicatorMark,
    MenuBase,
    Separator,
    Icon,
    IconFolder,
    IconInformation,
    IconWarning,
    IconCritical,
    IconOnColour,
    Danger,
};

// The colour of that name in the theme in use (useDarkColours).
QColor themeColour(ThemeColour name);
// The colour of that name in the dark or the light theme.
QColor themeColour(ThemeColour name, bool dark);
// Which of the two themes themeColour() answers from: set whenever the theme is shown.
void useDarkColours(bool dark);
bool usesDarkColours();

// The colors of every window, built from the named colours.
QPalette lightPalette();
QPalette darkPalette();

} // namespace chrono_text
