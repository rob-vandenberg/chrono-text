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

#include "editor_themes/vs_code_theme.h"
#include "import_export/import_choices.h"
#include "chrono/sections_window/c_settings_file.h"

#include <QByteArray>
#include <QDateTime>
#include <QString>

#include <QMap>
#include <QStringList>

#include <functional>
#include <optional>
#include <vector>

class QWidget;

// --- Version ------------------------------------------------------------
// imported_file.h 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: VS Code themes can be imported and exported; a theme whose name exists is overwritten or renamed
// v1.2.160: Every part of an imported file may be left out
// v1.0.133: Uses the Chrono C++ library
// v0.2.105: The choices of an import of shortcuts
// v0.2.104: The shortcuts of another editor, which can ask a question first
// v0.2.97: Initial release

namespace chrono_text {

class KeyboardCommands;

// A part of a file that can be imported on its own.
struct ImportedPart {
    enum class Kind { Settings, Shortcuts, Theme };
    Kind kind = Kind::Settings;
    QString path{};
    QDateTime created{};  // not valid when the file doesn't say it
    // Of the settings and the shortcuts: what to load. Asked when it is used, because shortcuts depend on those in use then.
    // The choices count for shortcuts only.
    std::function<CImportedSettings(ImportChoices choices)> content{};
    // Asks the user what `content` needs to know, when it needs something; false when cancelled.
    std::function<bool(ImportChoices choices, QWidget *parent)> ask{};
    // Of a theme: the file it gets in the folder of the user's themes, and its text.
    QString theme{};
    QByteArray text{};
    // Of a theme in the format of VS Code, which can have colors of the interface too.
    std::optional<VsCodeTheme> colors{};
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
// `names`: the themes there are; a question about each that comes with the same name, on top of `parent`.
CImportedSettings readForPreferences(const QString &path, const KeyboardCommands &commands, const QStringList &names, QWidget *parent);
// The names that themes got when they came in, by those they had: the settings of the same file choose them by these.
void useNewNames(CImportedSettings &settings, const QMap<QString, QString> &newNames);
CImportedSettings readForShortcuts(const QString &path, KeyboardCommands &commands, ImportChoices choices, QWidget *parent);
// The content of a part with shortcuts. The commands have the default shortcuts and custom texts afterwards when the choices say so.
CImportedSettings shortcutsOf(const ImportedPart &part, KeyboardCommands &commands, ImportChoices choices);

} // namespace chrono_text
