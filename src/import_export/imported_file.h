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

#include "shared/sections_window/c_settings_file.h"

#include <QByteArray>
#include <QDateTime>
#include <QString>

#include <functional>
#include <vector>

class QWidget;

// --- Version ------------------------------------------------------------
// imported_file.h 0.2.104

// --- Version history ----------------------------------------------------
// v0.2.104: The shortcuts of another editor, which can ask a question first
// v0.2.97: Initial release

namespace chrono_text {

class KeyboardCommands;

// A part of a file that can be imported on its own.
struct ImportedPart {
    enum class Kind { Settings, Shortcuts, Theme };
    Kind kind = Kind::Settings;
    QString path;
    QDateTime created;  // not valid when the file doesn't say it
    // Of the settings and the shortcuts: what to load. Asked when it is used, because shortcuts depend on those in use then.
    std::function<CImportedSettings()> content;
    // Asks the user what `content` needs to know, when it needs something; false when cancelled.
    std::function<bool(QWidget *parent)> ask;
    // Of a theme: the file it gets in the folder of the user's themes, and its text.
    QString theme;
    QByteArray text;
};

// What a file from anywhere holds, recognized by its content and never by its name.
struct ImportedFile {
    QString path;
    enum class Problem { None, Unreadable, Nothing, OtherProgram, ThemeName };
    Problem problem = Problem::None;
    QString program;  // of another program's file
    std::vector<ImportedPart> parts;

    const ImportedPart *part(ImportedPart::Kind kind) const;
};

ImportedFile findParts(const QString &path, const KeyboardCommands &commands);

// What Import in Preferences and in Keyboard Shortcuts takes out of a file; the themes of a file of an older version go with the settings. For any other
// file: what it holds, and where that can be imported.
CImportedSettings readForPreferences(const QString &path, const KeyboardCommands &commands);
CImportedSettings readForShortcuts(const QString &path, const KeyboardCommands &commands, QWidget *parent);

} // namespace chrono_text
