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

#include <QSettings>
#include <QString>

#include <memory>

// --- Version ------------------------------------------------------------
// settings_folder.h 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v0.3.126: settingsAtStart: what a later start reads before it hands over
// v0.2.93: Initial release

namespace chrono_text {

// The folder with the settings, the user's own themes and own definition files: on this computer, or one that the user chose, such as a folder that
// is shared with other computers (Preferences › Files › Startup). Which one it is, is kept on this computer. Another choice counts from the next start on:
// then everything is copied as the program left it. Unsaved texts and the tabs are never in it.
namespace settings_folder {

// The one on this computer, with a slash at its end.
QString home();
// The one in use, with a slash at its end: home() until begin() has chosen.
QString folder();
// The file with the settings in a folder.
QString fileIn(const QString &folder);
bool hasSettings(const QString &folder);

// What the user chose, whether it counts already or from the next start on. Empty: this computer.
QString chosen();
// Whether a folder can take settings: it is there or can be made, and can be written.
bool canTake(const QString &folder);
// From the next start on. `takesCopy`: the settings of now are copied there; else those that are there count. False: the choice can't be kept.
bool choose(const QString &folder, bool takesCopy);

// What went wrong at the start, for one sentence to the user.
struct Problem {
    enum class Kind { None, Unreachable, NotMoved };
    Kind kind = Kind::None;
    QString folder;
};

// Once, before the settings are read. A folder that can't be reached: the settings of this computer count for this run, and nothing is written there.
Problem begin();
// The settings in use.
std::unique_ptr<QSettings> settings();
// The settings begin() would take, to read only, without moving or copying anything: what a start must know before it hands its files to a
// window that runs.
std::unique_ptr<QSettings> settingsAtStart();
// Whether the folder can't be reached in this run.
bool isAway();
// Forgets what begin() chose; for the tests.
void end();

} // namespace settings_folder

} // namespace chrono_text
