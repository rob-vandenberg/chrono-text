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

#include "settings_pages/appearance_section.h"

#include "settings_pages/caret_page.h"
#include "settings_pages/theme_choice_page.h"
#include "settings_pages/highlighting_page.h"
#include "settings_pages/margins_page.h"
#include "settings_pages/special_characters_page.h"
#include "chrono/sections_window/c_settings_window.h"

// --- Version ------------------------------------------------------------
// appearance_section.cpp 1.2.160

// --- Version history ----------------------------------------------------
// v1.2.160: Files with clear names and places
// v1.0.133: Uses the Chrono C++ library
// v0.2.80: Special characters works
// v0.2.71: The same word elsewhere, matching tags and links
// v0.1.60: Themes are changed in the Theme Editor
// v0.1.59: The section is called Text area
// v0.1.58: The page Styles works
// v0.1.57: The sub-section Styles
// v0.0.40: Initial release

namespace chrono_text {

void addAppearancePages(CSettingsWindow &window, TextStyler &styler, TextHighlights &highlights, QSettings &settings)
{
    const int appearance = window.addSection(new SettingsPage(QT_TRANSLATE_NOOP("Settings", "Text area")));
    window.addSection(new ThemeChoicePage(styler, settings), appearance);
    window.addSection(new CaretPage(styler, settings), appearance);
    window.addSection(new MarginsPage(styler, settings), appearance);
    window.addSection(new HighlightingPage(highlights, settings), appearance);
    window.addSection(new SpecialCharactersPage(styler, settings), appearance);
}

} // namespace chrono_text
