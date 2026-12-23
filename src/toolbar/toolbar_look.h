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

#include "settings/application_color.h"

#include <QColor>

#include <QSettings>

// --- Version ------------------------------------------------------------
// toolbar_look.h 1.2.161

// --- Version history ----------------------------------------------------
// v1.2.161: No color of the interface in the code: from src/ui-themes and the base colours
// v0.2.87: Initial release

namespace chrono_text {

enum class IconStyle { Fluent, Filled, Standard };
// The order of the list in Settings.
enum class IconColor { Default, Red, Green, Blue, Purple, Cyan, Olive, Yellow, Accent, Own };

// Whether the toolbar shows and how its icons look: Window › Toolbar and menus, Toolbar.
struct ToolbarLook {
    bool isShown = true;
    bool isLarge = false;
    IconStyle style = IconStyle::Standard;
    bool isPartial = false;  // the color is only for one part of each icon
    IconColor color = IconColor::Default;
    QColor ownColor = applicationColor("toolbar_own");

    bool operator==(const ToolbarLook &) const = default;
};

ToolbarLook keptToolbarLook(const QSettings &settings);
void writeToolbarLook(QSettings &settings, const ToolbarLook &look);
// Whether it shows, alone: the menu of the toolbar changes nothing else.
void writeToolbarShown(QSettings &settings, bool isShown);

} // namespace chrono_text
