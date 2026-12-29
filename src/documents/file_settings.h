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

#include "documents/old_version.h"

#include <QString>

class QSettings;

// --- Version ------------------------------------------------------------
// file_settings.h 2.0.202

// --- Version history ----------------------------------------------------
// v2.0.202: The recent files are always in a submenu
// v1.2.174: The line ending of the system for a new file
// v1.2.162: Comment: the window is called Preferences
// v0.3.126: More than one instance
// v0.2.92: Backup, large files and dropped folders
// v0.2.90: The extension of session files
// v0.2.85: Links to folders in Folder as Workspace
// v0.1.57: Append extension
// v0.1.55: Initial release

namespace chrono_text {

// How files are opened, saved, watched and remembered (Preferences › Files). Every value starts at its default.
struct FileSettings {
    enum class StartFolder { OfCurrentFile, LastUsed, This };
    enum class Watch { CurrentFile, AllFiles, None };
    enum class LineEnding { Windows, Unix, Macintosh };
    // What a new file gets on this system until the user chooses. The tests put their own in its place.
    static LineEnding &usualLineEnding();
    enum class RecentShown { FileName, FullPath, Shortened };
    // One: a later start hands its files to the window that runs. AlwaysNew: every start has a window of its own. SessionInNew: a session file
    // opens in a window of its own, which saves it when it closes.
    enum class Instances { One, AlwaysNew, SessionInNew };
    static constexpr int leastSeconds = 1;
    static constexpr int mostSeconds = 300;
    static constexpr int mostRecentFiles = 30;
    static constexpr int leastPathLength = 1;
    static constexpr int mostPathLength = 259;

    // Startup
    bool reopensFiles = true;
    bool restoresUnsaved = true;  // counts only while reopensFiles is on: see keepsUnsaved()
    int backupSeconds = 7;
    bool showsUnreachable = false;
    bool opensNewFile = false;
    Instances instances = Instances::One;
    // Opening and saving
    StartFolder startFolder = StartFolder::OfCurrentFile;
    QString folder;
    Watch watch = Watch::CurrentFile;
    bool reloadsWithoutAsking = false;
    bool goesToLastLine = false;
    bool detectsCharacterSet = true;
    bool asksBeforeSaveAll = true;
    bool followsWorkspaceLinks = false;
    QString sessionExtension;  // a file with it opens as a session; empty: none does
    bool appendsExtension = true;  // of the language type Save As starts with; off: it starts with All types
    bool opensDroppedFolders = false;  // their files; off: a dropped folder goes to Folder as Workspace

    // Backup
    OldVersionRules::Kind oldVersion = OldVersionRules::Kind::None;
    bool hasOldVersionFolder = false;
    QString oldVersionFolder;

    // Large files
    static constexpr int mostLargeFrom = 2046;
    bool limitsLargeFiles = true;
    int largeFrom = 200;  // MB
    bool largeHasNoWrap = true;
    bool largeHasMatching = false;
    bool largeHasCompletion = false;
    bool largeHasSameWord = false;
    bool largeHasLinks = false;
    bool opensHugeWithoutAsking = false;

    // New files
    LineEnding lineEnding = usualLineEnding();
    QString encoding = QStringLiteral("UTF-8");
    bool opensAsciiAsUtf8 = true;
    QString language = QStringLiteral("normal");
    bool firstLineNamesTab = false;
    // Recent files
    int recentFiles = 10;
    RecentShown recentShown = RecentShown::FullPath;
    int recentLength = 60;
    bool checksRecentFiles = false;

    // Leaving keeps the unsaved texts for the next start, and asks nothing.
    bool keepsUnsaved() const { return reopensFiles && restoresUnsaved; }
    bool operator==(const FileSettings &) const = default;
};

FileSettings keptFileSettings(const QSettings *settings);
void keepFileSettings(QSettings &settings, const FileSettings &files);

// Every encoding a new file can have, by the name it has in the Encoding menu.
QStringList newFileEncodings();

} // namespace chrono_text
