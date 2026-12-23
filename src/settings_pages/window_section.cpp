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

#include "settings_pages/window_section.h"

#include "main_window.h"
#include "settings_pages/multi_instance_page.h"
#include "settings_pages/tabs_page.h"
#include "settings_pages/toolbar_and_menus_page.h"
#include "chrono/sections_window/c_settings_window.h"

// --- Version ------------------------------------------------------------
// window_section.cpp 1.2.160

// --- Version history ----------------------------------------------------
// v1.2.160: Files with clear names and places
// v1.0.133: Uses the Chrono C++ library
// v0.3.128: Multi-instance, after Tabs
// v0.2.98: Toolbar and menus comes first
// v0.1.54: Initial release

namespace chrono_text {

void addWindowPages(CSettingsWindow &window, MainWindow &mainWindow, QSettings &settings)
{
    const int section = window.addSection(new SettingsPage(QT_TRANSLATE_NOOP("Settings", "Window")));
    window.addSection(new ToolbarAndMenusPage(mainWindow), section);
    window.addSection(new TabsPage(*mainWindow.documentTabs(), settings), section);
    window.addSection(new MultiInstancePage(*mainWindow.fileCommands(), settings, mainWindow), section);
}

} // namespace chrono_text
