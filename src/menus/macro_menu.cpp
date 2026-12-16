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

#include "menus.h"

// --- Version ------------------------------------------------------------
// macro_menu.cpp 0.2.108

// --- Version history ----------------------------------------------------
// v0.2.108: Edit Macros
// v0.2.107: Run a Macro Multiple Times
// v0.2.106: Initial release

// The saved macros come below these.
const MenuDefinition &macroMenu()
{
    static const MenuDefinition menu{QT_TRANSLATE_NOOP("Menu", "&Macro"), {
        {0, QT_TRANSLATE_NOOP("Menu", "Start &Recording"), "", Command::StartRecording},
        {0, QT_TRANSLATE_NOOP("Menu", "S&top Recording"), "", Command::StopRecording},
        {0, QT_TRANSLATE_NOOP("Menu", "&Playback"), "Ctrl+Shift+P", Command::PlayMacro},
        {0, QT_TRANSLATE_NOOP("Menu", "&Save Current Recorded Macro..."), "", Command::SaveMacro},
        {0, QT_TRANSLATE_NOOP("Menu", "Run a Macro &Multiple Times..."), "", Command::RunMacro},
        {0, QT_TRANSLATE_NOOP("Menu", "&Edit Macros..."), "", Command::EditMacros},
    }, "Macro"};
    return menu;
}
