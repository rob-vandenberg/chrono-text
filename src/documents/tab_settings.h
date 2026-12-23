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

class QSettings;

// --- Version ------------------------------------------------------------
// tab_settings.h 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v0.2.84: The preview at the document map
// v0.2.82: Hidden, several rows, vertical, large, locked, the longest name, Ctrl+Tab and the preview
// v0.1.57: The other set of state icons
// v0.1.54: Initial release

namespace chrono_text {

// How the row of tabs looks and what closes a tab (Preferences › Window › Tabs). Every value starts at its default.
struct TabSettings {
    bool hasBar = true;             // a coloured bar on the active tab
    bool othersAreDimmed = true;    // the other tabs in another colour
    bool hasCloseButton = true;
    bool hasPinButton = true;
    bool othersHaveButtons = false;     // the other tabs show their buttons too, not only under the mouse
    bool doubleClickCloses = false;
    bool closingTheLastLeaves = false;  // the program, instead of making a new tab
    bool hasOtherIcons = false;         // the other set of icons for saved, unsaved and read-only
    bool isHidden = false;
    bool hasRows = false;               // as many rows as the tabs need
    bool isVertical = false;            // one below the other, at the left side; goes before several rows
    bool isSmall = true;
    bool isLocked = false;              // a tab can't be dragged to another place
    bool onlyPinnedHavePins = false;
    bool switchesWithList = true;       // Ctrl+Tab
    bool switchesToRecent = true;       // in the order they were used; else in the order of the tabs
    bool hasPreviews = false;
    bool hasMapPreviews = false;        // when pointing at a place in the Document Map
    int longestName = 0;                // in characters; 0 is no limit
    static constexpr int longestLimit = 1000;
    bool operator==(const TabSettings &) const = default;
};

TabSettings keptTabSettings(const QSettings *settings);
void keepTabSettings(QSettings &settings, const TabSettings &tabs);

} // namespace chrono_text
