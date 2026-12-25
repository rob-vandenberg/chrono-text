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

#include "editor_themes/vs_code_export.h"

#include "chrono/look/window_colours.h"
#include "chrono/vs_code_themes/vs_code_theme.h"
#include "chrono/vs_code_themes/vs_code_ui_colours.h"
#include "chrono_library.h"
#include "editor_themes/layered_theme.h"
#include "editor_themes/vs_code_editor_colors.h"

// --- Version ------------------------------------------------------------
// vs_code_export.cpp 2.0.187

// --- Version history ----------------------------------------------------
// v2.0.187: One import and one export for every Chrono program
// v1.3.186: Initial release

namespace chrono_text::vs_code_export {

QByteArray text(const LayeredTheme &theme)
{
    using chrono::ColourTable;
    const ColourTable &inUse = chrono::coloursOf(nullptr);
    VsCodeTheme result;
    // A color that both use, such as the background of the text, is that of the editor theme.
    vs_code_editor_colors::addTo(result, theme);
    vs_code_ui_colours::addTo(result, inUse.isDark() == theme.isDark ? inUse : theme.isDark ? ColourTable::dark() : ColourTable::light());
    return vs_code_theme::write(result);
}

} // namespace chrono_text::vs_code_export
