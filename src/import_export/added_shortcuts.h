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

#include "chrono/sections_window/c_settings_file.h"

#include "import_export/added_macros.h"
#include <QByteArray>
#include <QKeySequence>
#include <QList>
#include <QString>

#include <optional>
#include <vector>

// --- Version ------------------------------------------------------------
// added_shortcuts.h 2.0.195

// --- Version history ----------------------------------------------------
// v2.0.195: Says what a place is
// v2.0.187: One import and one export for every Chrono program
// v1.0.133: Uses the Chrono C++ library
// v0.2.107: The macros of the file
// v0.2.105: Its keys win, or come in only when they are free
// v0.2.97: Initial release

namespace chrono_text {

class KeyboardCommands;

// What the shortcuts file of the reference program holds: only the keys that the user changed there. So Import adds them: the commands in it
// get their new keys, its macros come behind those that are here, and every other command and the custom texts stay as they are.
struct AddedShortcuts {
    // A key of one command; none when the key was taken away there, or when it isn't known.
    struct Key {
        std::optional<QKeySequence> key;
        bool isKnown = true;
    };
    struct MenuKey {
        int command = 0;
        int place = 0;  // which of the default keys there it changes
        Key key;
    };
    struct TextAreaKeys {
        int command = 0;
        int menuItem = 0;  // not 0: it belongs to that menu item
        QList<Key> keys;   // all of them
    };
    std::vector<MenuKey> menuKeys;
    std::vector<TextAreaKeys> textAreaKeys;
    struct NamedMacro {
        QString name;
        QString submenu;
        Key key;
        QList<added_macros::Action> actions;
    };
    std::vector<NamedMacro> macros;
    int ownCommands = 0;
    int plugins = 0;
};

// None when the bytes are no such file, or a damaged one.
std::optional<AddedShortcuts> readAddedShortcuts(const QByteArray &bytes);
// The keys in use with those of the file, as the values that the commands load, and a note about what was taken over and what wasn't. The checks of
// the window count: no two commands of the same window share a key, and a reserved key is never given.
CImportedSettings withAdded(const AddedShortcuts &added, const KeyboardCommands &commands);

} // namespace chrono_text
