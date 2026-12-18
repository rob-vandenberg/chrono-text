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

#include "import_export/import_choices.h"
#include "macros/macros.h"
#include "chrono/sections_window/c_settings_file.h"

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QVariantMap>

#include <utility>

// --- Version ------------------------------------------------------------
// shortcuts_file.h 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.106: The part "Macros"
// v0.2.105: An import adds to the shortcuts in use
// v0.2.97: Initial release

namespace chrono_text {

class KeyboardCommands;

// The keyboard shortcuts, the custom texts and the macros as the parts "Shortcuts", "Custom texts" and "Macros" of a file of Export and Import. A command stands in it by
// the name under which its keys are kept too: its place in the menus in English, or its name in the text area. So another language or a
// later version finds it again.
namespace shortcuts_file {

extern const QString shortcutsPart;
extern const QString customTextsPart;
extern const QString macrosPart;

// The commands whose keys differ from the default, every custom text and every macro.
QJsonObject parts(const KeyboardCommands &commands);
// What a file has. Keys are written as KeyboardCommands::keysText() does.
struct Content {
    QList<std::pair<QString, QString>> commands;  // the name and the keys
    bool hasTexts = false;
    QList<std::pair<QString, QString>> texts;     // the text and its keys
    struct ImportedMacro {
        Macro macro;  // without an id; a custom text in its steps is named by the text itself
        QString keys;
    };
    QList<ImportedMacro> macros;
    int skipped = 0;  // what is none of these
};
Content read(const QJsonObject &parts);
// The same from the settings of a file of an older version.
Content read(const QVariantMap &settings);
// The shortcuts in use with those of the file, as the values that the commands load. The macros of the file come behind those that are here: never in
// the place of one, and not again when the same one is here already.
CImportedSettings values(const Content &content, const KeyboardCommands &commands, ImportChoices choices);
// Whether a value in a file of an older version, which has all settings together, is one of these.
bool isOne(const QString &key);

} // namespace shortcuts_file

} // namespace chrono_text
