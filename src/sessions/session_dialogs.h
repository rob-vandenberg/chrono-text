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

class QWidget;

// --- Version ------------------------------------------------------------
// session_dialogs.h 0.2.90

// --- Version history ----------------------------------------------------
// v0.2.90: Initial release

namespace chrono_text {

// What the save window of a session gave; the path is empty when it was cancelled.
struct SessionSaveChoice {
    QString path;
    bool withFolders = false;
};

// The windows that ask for a session file. The tests put their own in their place.
struct SessionDialogs {
    // `extension`: that of session files, without its dot; empty: none was chosen in the settings.
    std::function<QString(QWidget *parent, const QString &folder, const QString &extension)> chooseToLoad;
    // `hasFolders`: there are folders in Folder as Workspace to save too.
    std::function<SessionSaveChoice(QWidget *parent, const QString &folder, const QString &extension, bool hasFolders)> chooseToSave;
};

SessionDialogs standardSessionDialogs();

} // namespace chrono_text
