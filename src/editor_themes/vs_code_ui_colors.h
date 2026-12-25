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

#include "chrono/look/colour_table.h"

// --- Version ------------------------------------------------------------
// vs_code_ui_colors.h 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Initial release

namespace chrono_text {

struct VsCodeTheme;

// The colors of the interface in a color theme of VS Code, as a UI theme of this program and back.
namespace vs_code_ui_colors {

// Whether the theme says anything about the interface.
bool areIn(const VsCodeTheme &theme);
// What the theme lacks is as VS Code shows it without that (vs_code_colors.h). A text that is below 3:1 on its background is made readable.
chrono::ColourTable from(const VsCodeTheme &theme);
void addTo(VsCodeTheme &result, const chrono::ColourTable &colors);

} // namespace vs_code_ui_colors

} // namespace chrono_text
