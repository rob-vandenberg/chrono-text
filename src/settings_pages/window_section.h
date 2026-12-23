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

class CSettingsWindow;
class MainWindow;
class QSettings;

// --- Version ------------------------------------------------------------
// window_section.h 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v1.2.160: Files with clear names and places
// v0.1.54: Initial release

namespace chrono_text {

// Adds the section Window with its pages, Tabs, and Toolbar and menus, to the Preferences window.
void addWindowPages(CSettingsWindow &window, MainWindow &mainWindow, QSettings &settings);

} // namespace chrono_text
