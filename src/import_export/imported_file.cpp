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

#include "import_export/imported_file.h"

#include "editor_themes/theme_files.h"
#include "editor_themes/theme_folder.h"
#include "editor_themes/theme_json.h"
#include "import_export/added_shortcuts.h"
#include "import_export/color_choices.h"
#include "import_export/keybindings_file.h"
#include "import_export/shortcuts_file.h"
#include "keyboard_commands.h"
#include "settings_pages/theme_choice_page.h"
#include "settings_pages/themes_part.h"
#include "theme_editor/existing_theme_dialog.h"

#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>

#include <algorithm>
#include <memory>

// --- Version ------------------------------------------------------------
// imported_file.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: VS Code themes can be imported and exported; a theme whose name exists is overwritten or renamed
// v1.2.160: Files with clear names and places
// v1.2.155: Themes in JSON files
// v0.2.106: The part "Macros"
// v0.2.105: The choices of an import of shortcuts
// v0.2.104: The shortcuts of another editor
// v0.2.97: Initial release

namespace chrono_text {

namespace {

constexpr qint64 largestFile = 100 * 1024 * 1024;  // bytes; a file with many themes is a few percent of this

constexpr qsizetype largestStart = 1000;  // bytes; XML starts with a <, JSON with a {

const QString programName = QStringLiteral("Chrono Text");

QString text(const char *sentence)
{
    return QCoreApplication::translate("Import", sentence);
}

void addTheme(ImportedFile &found, const QByteArray &bytes)
{
    const QString name = QFileInfo(found.path).completeBaseName();
    const QString taken = theme_folder::taken(name);
    if (taken.isEmpty() && theme_folder::problemOf(name) != theme_folder::NameProblem::None)
        found.problem = ImportedFile::Problem::ThemeName;
    else
        found.parts.push_back({ImportedPart::Kind::Theme, found.path, {}, {}, {}, taken.isEmpty() ? theme_folder::fileOf(name) : taken, bytes});
}

void addColors(ImportedFile &found, const VsCodeTheme &theme)
{
    addTheme(found, {});
    if (!found.parts.empty())
        found.parts.back().colors = theme;
}

void findJson(ImportedFile &found, const QByteArray &bytes, const KeyboardCommands &commands)
{
    if (theme_folder::isTheme(bytes)) {
        addTheme(found, bytes);
        return;
    }
    const CSettingsFile::Content content = CSettingsFile::parse(bytes, programName);
    if (content.problem != CSettingsFile::Problem::None) {
        found.problem = content.problem == CSettingsFile::Problem::OtherProgram ? ImportedFile::Problem::OtherProgram : ImportedFile::Problem::Nothing;
        found.program = content.program;
        return;
    }
    const auto add = [&](ImportedPart::Kind kind, std::function<CImportedSettings(ImportChoices choices)> values) {
        found.parts.push_back({kind, found.path, content.created, std::move(values), {}, {}, {}});
    };
    if (content.parts.value(CSettingsFile::settingsPart).isObject()) {
        CImportedSettings settings;
        settings.values = CSettingsFile::values(content.parts.value(CSettingsFile::settingsPart).toObject(), settings.skipped);
        nameThemeFiles(settings.values);
        QVariantMap shortcuts;
        if (content.isOld) {  // all settings together
            for (auto each = settings.values.begin(); each != settings.values.end();) {
                const bool isTheme = ThemesPart::isTheme(each.key());
                if (isTheme) {
                    if (const auto theme = ThemesPart::themeFile(each.key(), each.value().toString()))
                        found.parts.push_back({ImportedPart::Kind::Theme, found.path, {}, {}, {}, theme->first, theme->second});
                    else
                        ++settings.skipped;
                }
                const bool isShortcut = shortcuts_file::isOne(each.key());
                if (isShortcut)
                    shortcuts.insert(each.key(), each.value());
                each = isTheme || isShortcut ? settings.values.erase(each) : std::next(each);
            }
        }
        add(ImportedPart::Kind::Settings, [settings](ImportChoices) { return settings; });
        if (!shortcuts.isEmpty()) {
            add(ImportedPart::Kind::Shortcuts, [own = shortcuts_file::read(shortcuts), &commands](ImportChoices choices) { return shortcuts_file::values(own, commands, choices); });
        }
    }
    if (content.parts.value(shortcuts_file::shortcutsPart).isObject() || content.parts.value(shortcuts_file::customTextsPart).isArray()
        || content.parts.value(shortcuts_file::macrosPart).isArray())
        add(ImportedPart::Kind::Shortcuts, [own = shortcuts_file::read(content.parts), &commands](ImportChoices choices) { return shortcuts_file::values(own, commands, choices); });
    // Settings, shortcuts, themes: the order in which they are shown.
    std::stable_sort(found.parts.begin(), found.parts.end(), [](const ImportedPart &a, const ImportedPart &b) { return a.kind < b.kind; });
    if (found.parts.empty())
        found.problem = ImportedFile::Problem::Nothing;
}

void findXml(ImportedFile &found, const QByteArray &bytes, const KeyboardCommands &commands)
{
    if (theme_folder::isTheme(bytes)) {
        addTheme(found, bytes);
        return;
    }
    if (const std::optional<AddedShortcuts> added = readAddedShortcuts(bytes))
        found.parts.push_back({ImportedPart::Kind::Shortcuts, found.path, {}, [added = *added, &commands](ImportChoices choices) { return withAdded(added, commands, choices); }, {}, {}, {}});
    else
        found.problem = ImportedFile::Problem::Nothing;
}

void addKeybindings(ImportedFile &found, const keybindings_file::Content &content, const KeyboardCommands &commands)
{
    const auto base = std::make_shared<keybindings_file::Base>(keybindings_file::Base::InUse);
    ImportedPart part;
    part.kind = ImportedPart::Kind::Shortcuts;
    part.path = found.path;
    part.content = [content, &commands, base](ImportChoices choices) { return keybindings_file::values(content, commands, *base, choices); };
    part.ask = [&commands, base](ImportChoices choices, QWidget *parent) {
        const std::optional<keybindings_file::Base> answer = keybindings_file::askBase(commands, choices, parent);
        *base = answer.value_or(*base);
        return answer.has_value();
    };
    found.parts.push_back(part);
}

// Why a window can't import the file: what it holds, and where that goes. `none`: the sentence for a file with nothing for the window.
QString refusalOf(const ImportedFile &found, const QString &none)
{
    QString sentence = none;
    if (found.problem == ImportedFile::Problem::Unreadable)
        sentence = text(QT_TRANSLATE_NOOP("Import", "The file can't be read. Nothing was changed."));
    else if (found.problem == ImportedFile::Problem::OtherProgram)
        sentence = text(QT_TRANSLATE_NOOP("Import", "This file has the settings of %1, not those of Chrono Text. Nothing was changed.")).arg(found.program);
    else if (found.part(ImportedPart::Kind::Settings) != nullptr)
        sentence = text(QT_TRANSLATE_NOOP("Import", "This file has settings. Import it in Preferences, or with File › Import...."));
    else if (found.part(ImportedPart::Kind::Shortcuts) != nullptr)
        sentence = text(QT_TRANSLATE_NOOP("Import", "This file has keyboard shortcuts. Import it in Keyboard Shortcuts, or with File › Import...."));
    else if (found.part(ImportedPart::Kind::Theme) != nullptr || found.problem == ImportedFile::Problem::ThemeName)
        sentence = text(QT_TRANSLATE_NOOP("Import", "This file has a theme. Import it in the Theme Editor, or with File › Import...."));
    return sentence + QStringLiteral("\n\n") + found.path;
}

} // namespace

const ImportedPart *ImportedFile::part(ImportedPart::Kind kind) const
{
    const auto found = std::find_if(parts.begin(), parts.end(), [kind](const ImportedPart &each) { return each.kind == kind; });
    return found == parts.end() ? nullptr : &*found;
}

ImportedFile findParts(const QString &path, const KeyboardCommands &commands)
{
    ImportedFile found;
    found.path = path;
    QFile file(path);
    // A folder or a device is no file to read.
    if (!QFileInfo(path).isFile() || !file.open(QIODevice::ReadOnly)) {
        found.problem = ImportedFile::Problem::Unreadable;
        return found;
    }
    if (file.size() > largestFile) {
        found.problem = ImportedFile::Problem::Nothing;
        return found;
    }
    const QByteArray bytes = file.readAll();
    if (file.error() != QFileDevice::NoError)
        found.problem = ImportedFile::Problem::Unreadable;
    else if (const std::optional<keybindings_file::Content> keybindings = keybindings_file::read(bytes))
        addKeybindings(found, *keybindings, commands);
    else if (const std::optional<VsCodeTheme> theme = vsCodeThemeIn(path))
        addColors(found, *theme);
    else if (bytes.left(largestStart).contains('<') && !bytes.left(bytes.indexOf('<')).contains('{'))
        findXml(found, bytes, commands);
    else
        findJson(found, bytes, commands);
    return found;
}

void useNewNames(CImportedSettings &settings, const QMap<QString, QString> &newNames)
{
    for (const TextMode mode : {TextMode::Light, TextMode::Dark, TextMode::HighContrastLight, TextMode::HighContrastDark}) {
        if (const auto chosen = settings.values.find(themeKeyOf(mode)); chosen != settings.values.end())
            *chosen = newNames.value(chosen->toString(), chosen->toString());
    }
}

CImportedSettings readForPreferences(const QString &path, const KeyboardCommands &commands, const QStringList &names, QWidget *parent)
{
    const ImportedFile found = findParts(path, commands);
    const ImportedPart *settings = found.part(ImportedPart::Kind::Settings);
    if (settings == nullptr) {
        CImportedSettings refused;
        refused.refusal = refusalOf(found, text(QT_TRANSLATE_NOOP("Import", "This file has no settings of Chrono Text, or it is damaged. Nothing was changed.")));
        return refused;
    }
    CImportedSettings imported = settings->content({});
    QStringList all = names;
    QMap<QString, QString> newNames;
    for (const ImportedPart &each : found.parts) {
        if (each.kind != ImportedPart::Kind::Theme)
            continue;
        const QString file = ExistingThemeDialog::fileFor(text_themes::shownName(each.theme), all, parent);
        if (file.isEmpty())
            continue;
        all += file;
        newNames.insert(each.theme, file);
        // As the program writes it, also one of before 1.2.155.
        const std::optional<LayeredTheme> theme = theme_files::from(each.text, file);
        imported.values.insert(ThemesPart::settingsKey(file), ThemesPart::settingsText(theme ? theme_json::write(*theme) : each.text));
    }
    useNewNames(imported, newNames);
    return imported;
}

CImportedSettings shortcutsOf(const ImportedPart &part, KeyboardCommands &commands, ImportChoices choices)
{
    if (choices.clears) {
        // Without any, all are the defaults; but no macro goes with its keys.
        CPassingSettings defaults;
        Macros::write(defaults.settings(), commands.macros()->all());
        commands.load(defaults.settings());
    }
    return part.content(choices);
}

CImportedSettings readForShortcuts(const QString &path, KeyboardCommands &commands, ImportChoices choices, QWidget *parent)
{
    const ImportedFile found = findParts(path, commands);
    if (const ImportedPart *shortcuts = found.part(ImportedPart::Kind::Shortcuts); shortcuts != nullptr) {
        if (!shortcuts->ask || shortcuts->ask(choices, parent))
            return shortcutsOf(*shortcuts, commands, choices);
        CImportedSettings cancelled;
        cancelled.isCancelled = true;
        return cancelled;
    }
    CImportedSettings refused;
    refused.refusal = refusalOf(found, text(QT_TRANSLATE_NOOP("Import", "This file has no keyboard shortcuts of Chrono Text, or it is damaged. Nothing was changed.")));
    return refused;
}

} // namespace chrono_text
