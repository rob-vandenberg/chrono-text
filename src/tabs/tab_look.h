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

#include <array>

// --- Version ------------------------------------------------------------
// tab_look.h 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: High contrast, and Custom with the UI colors of an imported VS Code theme
// v0.2.82: Initial release

namespace chrono_text {

struct TextTheme;

// What a tab shows apart from its place: its color and its name.
namespace tab_look {

constexpr int colors = 5;
// Enough for text of this size (WCAG 2, level AA).
constexpr double readableContrast = 4.5;

// Colors 1 to 5 of the theme, for light or dark; a theme without them has those of the default theme. Each is moved towards `base`, the tab without a color, until `text` is easy to read on it.
std::array<QColor, colors> colorsOf(const TextTheme &theme, bool isDark, const QColor &text, const QColor &base, double leastContrast = readableContrast);
// As WCAG counts it, from 1 to 21.
double contrast(const QColor &one, const QColor &other);
QColor mixed(const QColor &one, const QColor &other, double share);

// At most `longest` characters, cut in the middle so that the extension stays; 0 is no limit.
QString shortened(const QString &name, int longest);

} // namespace tab_look

} // namespace chrono_text
