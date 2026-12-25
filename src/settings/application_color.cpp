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

#include "settings/application_color.h"

#include "chrono/look/ui_theme_file.h"
#include "chrono/look/window_colours.h"

// --- Version ------------------------------------------------------------
// application_color.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Two kinds of high contrast, and Custom with the UI colors of an imported VS Code theme
// v1.2.161: Initial release: the colors that only Chrono Text has, from its own UI theme files

namespace chrono_text {

QColor applicationColor(const char *name)
{
    [[maybe_unused]] static const bool isRead = [] {
        chrono::useApplicationColours(QStringLiteral(":/ui-themes/ui-theme-dark.json"), QStringLiteral(":/ui-themes/ui-theme-light.json"),
                                      QStringLiteral(":/ui-themes/ui-theme-high-contrast-dark.json"), QStringLiteral(":/ui-themes/ui-theme-high-contrast-light.json"));
        return true;
    }();
    return chrono::coloursOf(nullptr).colour(QStringLiteral("chrono-text"), QLatin1String(name));
}

} // namespace chrono_text
