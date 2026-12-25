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

#include <QStringList>

// --- Version ------------------------------------------------------------
// vs_code_editor_colors.h 2.0.187

// --- Version history ----------------------------------------------------
// v2.0.187: One import and one export for every Chrono program
// v1.3.186: Initial release

namespace chrono {
struct VsCodeTheme;
}

namespace chrono_text {

struct LayeredTheme;

// The colors of the text area in a color theme of VS Code, as a theme of this program and back.
namespace vs_code_editor_colors {

// Whether the theme says anything about the text area.
bool areIn(const chrono::VsCodeTheme &theme);
// Its scopes fill the standard colors, and those of one language that language. What the theme lacks is as VS Code shows it without that
// (chrono/vs_code_themes/vs_code_colours.h), but for the tab colors 1 to 5, which it doesn't have: they are those of the program.
LayeredTheme from(const chrono::VsCodeTheme &theme);
// What the format can hold: the general colors that it has too, the standard colors, and for each language the color that most of its parts with one
// standard color have, when that is another.
void addTo(chrono::VsCodeTheme &result, const LayeredTheme &theme);

} // namespace vs_code_editor_colors

} // namespace chrono_text
