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

#include "documents/bookmarks.h"
#include "documents/text_place.h"

#include <QByteArray>
#include <QString>
#include <QStringList>

#include <array>
#include <optional>
#include <vector>

// --- Version ------------------------------------------------------------
// session_file.h 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v0.3.126: sessionExtensionOf and isSessionPath, for a start that has no window yet
// v0.2.90: Initial release

namespace chrono_text {

// A tab in a session file.
struct SessionTab {
    QString path;
    TextPlace place;
    int scrollWidth = 1;
    QString language;  // as the Language menu shows it in English
    QString encoding;  // a character set of the Encoding menu; empty for the others, which the file itself tells
    bool isReadOnly = false;
    bool isPinned = false;
    int tabColor = 0;  // as in Document
    std::optional<bool> wrapsLines;
    std::vector<bookmarks::Line> bookmarks;
};

// What a session file holds: the tabs of both areas, and the roots of Folder as Workspace.
struct SessionFile {
    struct Area {
        std::vector<SessionTab> tabs;
        int current = 0;
    };
    struct Root {
        QString path;
        QStringList unfolded;  // full paths
    };
    std::array<Area, 2> areas;
    int areaInUse = 0;
    std::optional<std::vector<Root>> roots;  // none: saved without them
    QString selected;                        // in Folder as Workspace
};

QByteArray sessionBytes(const SessionFile &session);

// None when the bytes are no session, or a damaged one. What is not known in it is left out.
std::optional<SessionFile> readSession(const QByteArray &bytes);

// The extension of session files in Preferences › Files › Opening and saving, however it was typed ("ses", ".ses" or "*.ses"), without its dot.
QString sessionExtensionOf(const QString &written);
// Whether a file is a session by its name: it has that extension and is there.
bool isSessionPath(const QString &path, const QString &written);

} // namespace chrono_text
