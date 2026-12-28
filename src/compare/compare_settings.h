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

#include "compare/compared_lines.h"

// --- Version ------------------------------------------------------------
// compare_settings.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

class QSettings;

namespace chrono_text {

// What Preferences › Compare changes.
struct CompareSettings {
    bool firstIsNew = false;         // else the file that was set as first is the old one
    bool showsOldLast = false;       // at the right or the bottom
    bool takesNextTab = false;       // else the one before the active tab
    bool warnsAboutEncodings = true;
    bool wrapsAround = false;
    bool goesToFirstAgain = false;   // also after comparing the same files again
    bool hasCompactBar = true;
    bool operator==(const CompareSettings &) const = default;
};

CompareSettings keptCompareSettings(const QSettings *settings);
void keepCompareSettings(QSettings &settings, const CompareSettings &compare);

// The ticks of the menu.
struct CompareMenuTicks {
    CompareTicks ticks;
    bool showsBar = true;
    bool operator==(const CompareMenuTicks &) const = default;
};

CompareMenuTicks keptCompareTicks(const QSettings *settings);
void keepCompareTicks(QSettings &settings, const CompareMenuTicks &ticks);

} // namespace chrono_text
