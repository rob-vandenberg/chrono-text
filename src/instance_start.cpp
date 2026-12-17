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

#include "instance_start.h"

#include "sessions/session_file.h"

// --- Version ------------------------------------------------------------
// instance_start.cpp 0.3.126

// --- Version history ----------------------------------------------------
// v0.3.126: Initial release

namespace chrono_text {

InstanceStart instanceStart(const FileSettings &files, const QStringList &paths, bool isMultiAsked)
{
    using Instances = FileSettings::Instances;
    if (files.instances == Instances::SessionInNew) {
        // The first session file is the one the window saves; the others only add their tabs.
        for (const QString &path : paths) {
            if (isSessionPath(path, files.sessionExtension))
                return {.hasOwnWindow = true, .session = path};
        }
    }
    return {.hasOwnWindow = isMultiAsked || files.instances == Instances::AlwaysNew, .session = {}};
}

} // namespace chrono_text
