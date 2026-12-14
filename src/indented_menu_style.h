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

class QStyle;
class QStyleOption;
class QStyleOptionMenuItem;
class QWidget;

class QAction;

// --- Version ------------------------------------------------------------
// indented_menu_style.h 0.0.6

// --- Version history ----------------------------------------------------
// v0.0.6: Copied from Chrono IP Scanner 1.2.98

namespace chrono_text {

// The View menu's Only ticks stand one or two steps in (the owner's mockup, 4 December 2026): the program's own style
// draws a marked item's tick box, text and highlight a tick box and its spacing further right per step.

// Marks the menu item to be drawn `level` steps in.
void indentMenuItem(QAction* action, int level);
// For a menu item marked by indentMenuItem: its option moved right by its steps into `moved`, and true.
bool indentedMenuItem(const QStyle& style, const QStyleOption* option, const QWidget* widget,
                      QStyleOptionMenuItem* moved);

} // namespace chrono_text
