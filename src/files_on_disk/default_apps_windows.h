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

#include <QString>

// --- Version ------------------------------------------------------------
// default_apps_windows.h 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Initial release: Windows

namespace chrono_text {

// Which program Windows opens a kind of file with. Windows lets only the person choose it, in its own Settings; a program can only show it, and open
// the page where it is chosen.
namespace default_apps {

// The name of the program for files with this extension, such as "Notepad"; empty when there is none.
QString programFor(const QString &extension);
// The page "Default apps" in the Settings of Windows, at Chrono Text itself when it is installed.
void openPage();

} // namespace default_apps

} // namespace chrono_text
