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

#include "import_export/import_and_export.h"
#include "chrono/dialog/c_window_blocker.h"

#include "chrono/dialog/c_dialog_box.h"
#include "documents/text_styler.h"
#include "editor_themes/text_theme.h"
#include "editor_themes/theme_export.h"
#include "editor_themes/theme_files.h"
#include "editor_themes/theme_folder.h"
#include "editor_themes/theme_json.h"
#include "editor_themes/vs_code_export.h"
#include "files_on_disk/shown_path.h"
#include "import_export/color_choices.h"
#include "import_export/export_window.h"
#include "import_export/imported_file.h"
#include "import_export/import_window.h"
#include "keyboard_commands.h"
#include "editor_themes/vs_code_editor_colors.h"
#include "theme_editor/existing_theme_dialog.h"
#include "theme_editor/theme_editor_window.h"
#include "view/kept_window_places.h"
#include "chrono/sections_window/c_settings_file.h"
#include "chrono/sections_window/c_settings_window.h"

#include <QCoreApplication>
#include <QFileDialog>
#include <QFileInfo>
#include <QSettings>

#include <algorithm>
#include <optional>

// --- Version ------------------------------------------------------------
// import_and_export.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: VS Code themes can be imported and exported; a theme whose name exists is overwritten or renamed
// v1.3.180: This kind of window opens at the size and place where it was left
// v1.2.174: Paths are shown as Windows writes them
// v1.2.162: Comment: the window is called Preferences
// v1.2.160: Files with clear names and places
// v1.2.156: The shared CDialogBox
// v1.2.155: Themes are JSON files, each a whole theme
// v1.0.143: Export takes the themes for light and dark mode
// v1.0.133: Uses the Chrono C++ library
// v0.2.106: The shortcuts come with the macros
// v0.2.105: The choices of an import of shortcuts
// v0.2.104: A file can ask a question before it is imported
// v0.2.97: Initial release

namespace chrono_text {

namespace {

QString text(const char *sentence)
{
    return QCoreApplication::translate("Import", sentence);
}

void tell(QWidget *parent, CDialogBox::Type type, const QString &title, const QString &sentence)
{
    CDialogBox message(title, sentence, type, CDialogBox::Ok, parent);
    message.setTextFormat(Qt::PlainText);
    message.ask();
}

} // namespace

ImportAndExport::ImportAndExport(QSettings &settings, KeyboardCommands &commands, TextStyler &styler, Windows windows)
    : m_settings(settings)
    , m_commands(commands)
    , m_styler(styler)
    , m_windows(std::move(windows))
    , m_chooseFiles([](QWidget *parent, const QString &folder, ImportChoices &choices) {
        const QString filter = text(QT_TRANSLATE_NOOP("Import", "Files of Export (*.json *.jsonc *.xml)")) + QStringLiteral(";;") + text(QT_TRANSLATE_NOOP("Import", "All files (*)"));
        QFileDialog dialog(parent, text(QT_TRANSLATE_NOOP("Import", "Import")), folder, filter);
        dialog.setOption(QFileDialog::DontUseNativeDialog);
        dialog.setFileMode(QFileDialog::ExistingFiles);
        addImportChoices(dialog, choices);
        kept_window_places::keep(&dialog, QStringLiteral("import"));
        return CWindowBlocker::ask(&dialog) == QDialog::Accepted ? dialog.selectedFiles() : QStringList();
    })
{
}

void ImportAndExport::exportFiles(QWidget *parent)
{
    openExport(text(QT_TRANSLATE_NOOP("Import", "Export")), text(QT_TRANSLATE_NOOP("Import", "Choose what you want to export.")), parent);
}

void ImportAndExport::exportBeforeDeleting(QWidget *parent)
{
    openExport(text(QT_TRANSLATE_NOOP("Import", "Export Before Deleting")),
               text(QT_TRANSLATE_NOOP("Import", "Choose what to keep in a file before all settings are deleted.")), parent);
}

void ImportAndExport::openExport(const QString &title, const QString &sentence, QWidget *parent)
{
    const auto fileOf = [](const WithWindow &with) {
        std::vector<ExportedFile> files;
        with([&files](CSettingsWindow &window) {
            files.push_back({window.proposedFileName(), CSettingsFile::text(QStringLiteral("Chrono Text"), window.fileParts())});
        });
        return files;
    };
    // The themes of Preferences › Text area › Theme, one for each mode, as they are now: the
    // user's own file, or the shipped one when it is unchanged. One file when both are the same. A factory reset keeps
    // the user's own themes, so these are all that need keeping.
    std::vector<ExportPart::Kind> themes{{ThemeEditorWindow::tr("Chrono Text theme (*.json)"), {}},
                                         {ThemeEditorWindow::tr("Theme for other programs (*.xml)"), {}},
                                         {ThemeEditorWindow::tr("VS Code theme (*.json)"), {}}};
    QStringList damaged;
    const ModeThemes &modes = m_styler.modeThemes();
    QStringList names{modes.light, modes.dark};
    // Every computer has the themes that the program ships for high contrast.
    bool hasHighContrast = false;
    for (const TextMode mode : {TextMode::HighContrastLight, TextMode::HighContrastDark}) {
        const QString &name = modes.of(mode);
        if (name == defaultThemeOf(mode) && !QFileInfo::exists(text_themes::ownFile(name)))
            continue;
        hasHighContrast = true;
        names.append(name);
    }
    names.removeDuplicates();
    for (const QString &name : names) {
        const QString file = text_themes::find(name);
        if (!QFileInfo::exists(file))
            continue;
        // The whole theme, also when the user's file has only changes: it looks the same on another computer.
        const QString shown = text_themes::shownName(name);
        if (const std::optional<LayeredTheme> theme = theme_files::read(file)) {
            themes[0].files.push_back({theme_folder::fileOf(shown), theme_json::write(*theme)});
            themes[1].files.push_back({shown + QStringLiteral(".xml"), theme_export::text(*theme)});
            themes[2].files.push_back({theme_folder::fileOf(shown), vs_code_export::text(*theme)});
        } else
            damaged.append(text_themes::shownName(name));
    }
    const QString aboutThemes = hasHighContrast ? text(QT_TRANSLATE_NOOP("Import", "The themes for light mode, dark mode and high contrast"))
                                                : text(QT_TRANSLATE_NOOP("Import", "The themes for light and dark mode"));
    ExportWindow window({title, sentence},
                        {{text(QT_TRANSLATE_NOOP("Import", "Settings")), text(QT_TRANSLATE_NOOP("Import", "With your own keywords and extensions")), fileOf(m_windows.settings)},
                         {text(QT_TRANSLATE_NOOP("Import", "Keyboard shortcuts")), text(QT_TRANSLATE_NOOP("Import", "With your custom texts and macros")), fileOf(m_windows.shortcuts)},
                         {text(QT_TRANSLATE_NOOP("Import", "Themes")), aboutThemes, themes[0].files, themes}},
                        CSettingsWindow::lastFolder(&m_settings), parent);
    if (window.exec() != QDialog::Accepted)
        return;
    CSettingsWindow::keepFolder(&m_settings, window.folder());
    if (!damaged.isEmpty()) {
        tell(parent, CDialogBox::Type::Information, title,
             text(QT_TRANSLATE_NOOP("Import", "Not exported, because their theme files are damaged: %1.")).arg(damaged.join(QStringLiteral(", "))));
    }
}

void ImportAndExport::importFiles(QWidget *parent)
{
    ImportChoices choices;
    const QStringList paths = m_chooseFiles(parent, CSettingsWindow::lastFolder(&m_settings), choices);
    if (paths.isEmpty())
        return;
    CSettingsWindow::keepFolder(&m_settings, QFileInfo(paths.first()).absolutePath());
    std::vector<ImportedFile> files;
    for (const QString &path : paths)
        files.push_back(findParts(path, m_commands));
    ImportWindow window(std::move(files), parent);
    ImportedColors colors;
    window.setImporter([this, &window, &colors, choices](const std::vector<const ImportedPart *> &parts) {
        if (!m_windows.settle())
            return false;
        // After the changes are settled: the question is about the shortcuts in use.
        if (!std::all_of(parts.begin(), parts.end(), [&window, choices](const ImportedPart *part) { return !part->ask || part->ask(choices, &window); }))
            return false;
        const std::vector<ImportedPart> named = withNames(parts, window.colorTicks()->choices(), &window);
        if (named.empty())
            return false;
        import(named, choices, &window);
        for (const ImportedPart &part : named) {
            if (part.colors)
                colors.add(*part.colors, part.theme, window.colorTicks()->choices());
        }
        return true;
    });
    window.exec();
    if (!colors.isEmpty())
        m_windows.show(colors);
}

std::vector<ImportedPart> ImportAndExport::withNames(const std::vector<const ImportedPart *> &parts, ColorChoices colors, QWidget *parent) const
{
    std::vector<ImportedPart> named;
    QStringList names = m_styler.themeNames();
    QMap<QString, QString> newNames;
    for (const ImportedPart *part : parts) {
        ImportedPart own = *part;
        const bool hasEditorTheme = part->kind == ImportedPart::Kind::Theme && (!part->colors || (colors.editorColors && vs_code_editor_colors::areIn(*part->colors)));
        if (hasEditorTheme) {
            own.theme = ExistingThemeDialog::fileFor(text_themes::shownName(part->theme), names, parent);
            if (own.theme.isEmpty())
                continue;
            names += own.theme;
            newNames.insert(part->theme, own.theme);
        }
        named.push_back(own);
    }
    for (ImportedPart &part : named) {
        if (part.kind == ImportedPart::Kind::Settings) {
            part.content = [content = part.content, newNames](ImportChoices choices) {
                CImportedSettings settings = content(choices);
                useNewNames(settings, newNames);
                return settings;
            };
        }
    }
    return named;
}

void ImportAndExport::import(const std::vector<ImportedPart> &parts, ImportChoices choices, QWidget *parent)
{
    QStringList failed;
    QStringList notes;
    // The themes first: the settings can choose one of them.
    bool hasTheme = false;
    for (const ImportedPart &part : parts) {
        if (part.kind != ImportedPart::Kind::Theme || part.colors)
            continue;
        if (const std::optional<LayeredTheme> theme = theme_files::from(part.text, part.theme); theme && theme_files::save(part.theme, *theme))
            hasTheme = true;
        else
            failed.append(text(QT_TRANSLATE_NOOP("Import", "Theme \"%1\": the file %2 can't be written")).arg(text_themes::shownName(part.theme), shownPath(text_themes::ownFile(part.theme))));
    }
    if (hasTheme)
        m_styler.readThemesAgain();
    for (const ImportedPart &part : parts) {
        if (part.kind == ImportedPart::Kind::Settings)
            notes += keep(m_windows.settings, part, choices, text(QT_TRANSLATE_NOOP("Import", "Settings")), failed);
        else if (part.kind == ImportedPart::Kind::Shortcuts)
            notes += keep(m_windows.shortcuts, part, choices, text(QT_TRANSLATE_NOOP("Import", "Keyboard shortcuts")), failed);
    }
    if (!failed.isEmpty())
        notes.prepend(text(QT_TRANSLATE_NOOP("Import", "Not imported:")) + QLatin1Char('\n') + failed.join(QLatin1Char('\n')));
    if (!notes.isEmpty())
        tell(parent, failed.isEmpty() ? CDialogBox::Type::Information : CDialogBox::Type::Critical, text(QT_TRANSLATE_NOOP("Import", "Import")), notes.join(QStringLiteral("\n\n")));
}

QStringList ImportAndExport::keep(const WithWindow &with, const ImportedPart &part, ImportChoices choices, const QString &name, QStringList &failed)
{
    QStringList notes;
    bool isKept = m_settings.isWritable();
    if (isKept) {
        with([&](CSettingsWindow &window) {
            const CImportedSettings before = window.inUse();
            notes = window.use(part.kind == ImportedPart::Kind::Shortcuts ? shortcutsOf(part, m_commands, choices) : part.content(choices));
            window.apply();
            m_settings.sync();
            isKept = m_settings.status() == QSettings::NoError;
            if (!isKept) {  // the disk is full, for example
                window.use(before);
                window.apply();
            }
        });
    }
    if (isKept)
        return notes;
    failed.append(text(QT_TRANSLATE_NOOP("Import", "%1: the file %2 can't be written")).arg(name, shownPath(m_settings.fileName())));
    return {};
}

} // namespace chrono_text
