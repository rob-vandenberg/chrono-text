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

#include "recordable_commands.h"

#include "keyboard_commands.h"

#include <QStringList>

#include <algorithm>

// --- Version ------------------------------------------------------------
// recordable_commands.cpp 0.2.106

// --- Version history ----------------------------------------------------
// v0.2.106: Initial release

namespace chrono_text {

namespace {

// Each with everything in it when it ends in a slash.
const QStringList &recorded()
{
    static const QStringList all{
        QStringLiteral("File/New"), QStringLiteral("File/Reload from Disk"), QStringLiteral("File/Save"), QStringLiteral("File/Save All"),
        QStringLiteral("File/Close"), QStringLiteral("File/Close All"), QStringLiteral("File/Close Multiple Documents/"),
        QStringLiteral("Edit/"), QStringLiteral("Search/"), QStringLiteral("Encoding/"), QStringLiteral("Language/"),
        QStringLiteral("View/Move/Clone Current Document/"), QStringLiteral("View/Tab/"), QStringLiteral("View/Focus on Another View"),
        QStringLiteral("View/Hide Lines"), QStringLiteral("View/Fold All"), QStringLiteral("View/Unfold All"), QStringLiteral("View/Fold Current Level"),
        QStringLiteral("View/Unfold Current Level"), QStringLiteral("View/Fold Level/"), QStringLiteral("View/Unfold Level/"), QStringLiteral("Text area/"),
    };
    return all;
}

// Those of the menus above that are not.
const QStringList &leftOut()
{
    static const QStringList all{
        QStringLiteral("Edit/Auto-Completion/"), QStringLiteral("Edit/On Selection/Open File"),
        QStringLiteral("Edit/On Selection/Open Containing Folder in File Manager"), QStringLiteral("Edit/On Selection/Search on Internet"),
        QStringLiteral("Edit/Character Panel"), QStringLiteral("Edit/Clipboard History"), QStringLiteral("Search/Find Next"),
        QStringLiteral("Search/Find Previous"), QStringLiteral("Search/Select and Find Next"), QStringLiteral("Search/Select and Find Previous"),
        QStringLiteral("Search/Find (Volatile) Next"), QStringLiteral("Search/Find (Volatile) Previous"), QStringLiteral("Search/Incremental Search"),
        QStringLiteral("Search/Search Results Window"), QStringLiteral("Search/Next Search Result"), QStringLiteral("Search/Previous Search Result"),
        QStringLiteral("Search/Change History/Clear Change History"),
    };
    return all;
}

bool isIn(const QStringList &all, const QString &command)
{
    return std::any_of(all.cbegin(), all.cend(), [&command](const QString &each) { return each.endsWith(u'/') ? command.startsWith(each) : command == each; });
}

} // namespace

bool isRecorded(const QString &command)
{
    const bool opensWindow = command.endsWith(QStringLiteral("..."));
    return KeyboardCommands::isCustomText(command) || (!opensWindow && isIn(recorded(), command) && !isIn(leftOut(), command));
}

} // namespace chrono_text
