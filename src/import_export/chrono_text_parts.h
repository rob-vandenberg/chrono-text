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

#include "chrono/import_export/c_window_parts.h"
#include "editor_themes/layered_theme.h"

#include <QMap>
#include <QString>
#include <QStringList>

#include <functional>
#include <utility>
#include <vector>

// --- Version ------------------------------------------------------------
// chrono_text_parts.h 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: User Defined Languages are a part
// v2.0.189: Activate theme after import in File > Import...; library 7.1.105
// v2.0.188: Preview in File > Import...; library 7.1.104
// v2.0.187: New: one import and one export for every Chrono program

namespace chrono_text {

class KeyboardCommands;
class TextStyler;
class ThemeEditorWindow;
class UserLanguageCommands;
enum class TextMode;
// What Chrono Text has for the import and the export of every Chrono program: besides the settings, the UI theme and the keyboard shortcuts its editor
// themes, the languages of the user, and the files of other programs and of its own older versions.
class ChronoTextParts : public CWindowParts
{
public:
    // The other windows that change the same things.
    struct Windows {
        // Null when it isn't open.
        std::function<ThemeEditorWindow *()> themeEditor;
        // Each asks about unsaved changes first; false when the user wants to go on as it was.
        std::function<bool()> closeThemeEditor;
        std::function<bool()> closePreferences;
        std::function<bool()> settleMacros;
    };

    ChronoTextParts(QSettings &settings, CGeneralProgram &general, Window preferences, Window shortcuts, KeyboardCommands &commands, TextStyler &styler, UserLanguageCommands &languages,
                    Windows windows);

    bool has(chrono::FilePart part) const override;
    QStringList exportTo(chrono::ExportFile &file, chrono::FilePart part) override;
    void update(chrono::ExportFile &file) const override;
    void leaveOutDamaged(chrono::ExportFile &file) const override;
    std::optional<CFoundFile> findOther(const QString &path, const QByteArray &content) const override;
    QJsonObject editorThemeOf(const chrono::VsCodeTheme &theme) const override;
    // The editor theme too, that of themeToShow().
    bool canPreview(chrono::FilePart part) const override;
    void preview(const CFoundFile &file, const QList<chrono::FilePart> &parts) override;
    bool prepare(CFoundFile &file, const CChosenParts &chosen) override;
    QStringList take(chrono::FilePart part, const CFoundFile &file, const CChosenParts &chosen, QStringList &failed) override;
    void activate(QStringList &failed) override;

private:
    // With the theme files they come to.
    using Themes = std::vector<std::pair<QString, LayeredTheme>>;

    // The one editor theme of the file that Preview shows and that is activated, by its name there, when these parts come in: the one that the settings in
    // the file choose for the mode that shows then, else the first one for that mode, else the first one.
    QString themeToShow(const CFoundFile &file, const QList<chrono::FilePart> &parts) const;
    // Gives each theme its file in the folder of the user's themes, after a question when its name exists; Cancel leaves that one out.
    void nameThemes(CFoundFile &file, QWidget *over);
    // The file a theme gets, after a question when its name is one of `names` or no file can have it; empty: not this one.
    static QString fileFor(const QString &name, const QStringList &names, QWidget *over);
    // Gives each language its name here, after a question when that exists; Cancel leaves that one out.
    void nameLanguages(CFoundFile &file, bool hasThemes, QWidget *over) const;
    void takeLanguages(const CFoundFile &file, QStringList &failed);
    // Returns those that are written.
    QStringList takeSettingsBesideEditor(CFoundFile file, const CChosenParts &chosen, QStringList &failed);
    Themes save(const Themes &themes, QStringList &failed);
    void choose(const QMap<TextMode, QString> &themes);
    KeyboardCommands &m_commands;
    TextStyler &m_styler;
    UserLanguageCommands &m_languages;
    Windows m_windows;
    QString m_toActivate;  // the theme that activate() puts in use, by its name in the file and then by its theme file
};

} // namespace chrono_text
