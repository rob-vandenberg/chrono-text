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

#include <functional>

class QUrl;

// --- Version ------------------------------------------------------------
// files_on_disk/desktop_programs.h 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: The part for Windows has a file of its own
// v1.2.160: Files with clear names and places
// v0.2.89: The terminal, the trash and the program of a file
// v0.2.85: Tells a program file from a document
// v0.2.76: Initial release

namespace chrono_text {

// The programs of the desktop that this program hands things to. The tests put their own in their place.
struct Desktop {
    std::function<bool(const QUrl &)> open;              // in the program the desktop has for it
    std::function<void(const QString &path)> showFile;   // its folder in the file manager, with the file selected when that is possible
    std::function<bool(const QString &folder)> openTerminal = {};
    std::function<bool(const QString &path)> moveToTrash = {};       // false: the file is still there
    std::function<QString(const QString &path)> programFor = {};     // the desktop file of the program it opens in, such as "kate.desktop"; Windows: only ours
};

Desktop standardDesktop();

// Whether opening this file in the program the desktop has for it can start it: a program, a script that may be run, a starter.
bool isProgram(const QString &path);

} // namespace chrono_text
