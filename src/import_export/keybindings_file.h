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

#include <QByteArray>
#include <QString>

#include <optional>
#include <vector>

class QWidget;

// --- Version ------------------------------------------------------------
// keybindings_file.h 2.0.195

// --- Version history ----------------------------------------------------
// v2.0.195: A file with the whole set brings no question
// v2.0.187: One import and one export for every Chrono program
// v1.0.133: Uses the Chrono C++ library
// v0.2.105: Its keys win, or come in only when they are free; no text on the screen names the other editor
// v0.2.104: Initial release

namespace chrono_text {

class KeyboardCommands;

// keybindings.json of another editor: only what the user changed there. So an import adds it to the shortcuts in use, or to the ready-made set.
// The file with its shortcuts that comes with Chrono Text has the same format and is complete: it holds every default shortcut of the set.
namespace keybindings_file {

struct Line {
    QString key;
    QString command;         // without the "-" in front
    bool isRemoval = false;  // it takes the key away from the command; without a key all of them
    QString when;
    bool hasArguments = false;
};

struct Content {
    std::vector<Line> lines;
    int unreadable = 0;  // what the list has and is no shortcut
};

// None when the bytes are no such file, or a damaged one. Comments and a comma too many are allowed.
std::optional<Content> read(const QByteArray &bytes);

// Whether the file holds the whole set: then there is nothing to load first.
bool isComplete(const Content &content);

// What the lines are added to. With a complete file a command in it gets the keys of the file and no other; the other commands keep those in use.
enum class Base { InUse, ReadyMade, Complete };
CImportedSettings values(const Content &content, const KeyboardCommands &commands, Base base);

// Asks whether the set has to be there first, unless it is in use already; none when the user cancels.
std::optional<Base> askBase(const KeyboardCommands &commands, QWidget *parent);

} // namespace keybindings_file

} // namespace chrono_text
