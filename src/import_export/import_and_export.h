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

#include "import_export/color_choices.h"
#include "import_export/import_choices.h"

#include <QString>
#include <QStringList>

#include <functional>
#include <utility>
#include <vector>

class CSettingsWindow;
class QSettings;
class QWidget;

// --- Version ------------------------------------------------------------
// import_and_export.h 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: VS Code themes can be imported and exported; a theme whose name exists is overwritten or renamed
// v0.2.105: The choices of an import of shortcuts
// v0.2.97: Initial release

namespace chrono_text {

class KeyboardCommands;
class TextStyler;
struct ImportedColors;
struct ImportedPart;

// File › Import... and File › Export...: the settings, the keyboard shortcuts with the custom texts, and the themes, each in files of their own. The
// windows Preferences and Keyboard Shortcuts write and read the first two; they do it here too, without being open.
class ImportAndExport
{
public:
    // A window that is open, or one that is made for a moment and never shown.
    using WithWindow = std::function<void(const std::function<void(CSettingsWindow &window)> &action)>;
    struct Windows {
        WithWindow settings;
        WithWindow shortcuts;
        // Asks about unsaved changes in the windows that are open; false when the user wants to go on as it was.
        std::function<bool()> settle;
        // Shows imported colors in the Preferences window, where the user keeps them or not.
        std::function<void(const ImportedColors &colors)> show;
    };
    ImportAndExport(QSettings &settings, KeyboardCommands &commands, TextStyler &styler, Windows windows);

    void exportFiles(QWidget *parent);
    // The same before all settings are deleted.
    void exportBeforeDeleting(QWidget *parent);
    void importFiles(QWidget *parent);

    // Asks for the files to import, none when cancelled, and changes the choices for shortcuts. The tests put their own in its place.
    using FileChooser = std::function<QStringList(QWidget *parent, const QString &folder, ImportChoices &choices)>;
    void setFileChooser(FileChooser chooser) { m_chooseFiles = std::move(chooser); }

private:
    void openExport(const QString &title, const QString &sentence, QWidget *parent);
    // The parts as they come in: a theme whose name exists has the name the user chose, or is left out.
    std::vector<ImportedPart> withNames(const std::vector<const ImportedPart *> &parts, ColorChoices colors, QWidget *parent) const;
    void import(const std::vector<ImportedPart> &parts, ImportChoices choices, QWidget *parent);
    // Puts the part in use and keeps it; returns what the user has to know. Adds to `failed` when it can't be kept, and then all is as it was.
    QStringList keep(const WithWindow &with, const ImportedPart &part, ImportChoices choices, const QString &name, QStringList &failed);

    QSettings &m_settings;
    KeyboardCommands &m_commands;
    TextStyler &m_styler;
    Windows m_windows;
    FileChooser m_chooseFiles;
};

} // namespace chrono_text
