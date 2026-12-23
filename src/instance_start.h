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

#include "documents/file_settings.h"

#include <QString>
#include <QStringList>

// --- Version ------------------------------------------------------------
// instance_start.h 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v0.3.126: Initial release

namespace chrono_text {

// How a start goes on (Preferences › Files › Startup › More than one instance, and -multiInst).
struct InstanceStart {
    bool hasOwnWindow = false;  // false: it hands its files to the window that runs, when one runs
    QString session;            // the session file its window saves when it closes; empty: none
};

// `paths`: the files given at start. `isMultiAsked`: -multiInst was given.
InstanceStart instanceStart(const FileSettings &files, const QStringList &paths, bool isMultiAsked);

} // namespace chrono_text
