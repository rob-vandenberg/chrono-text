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

#include "import_export/chrono_text_parts.h"

#include "chrono/sections_window/c_settings_window.h"
#include "chrono/vs_code_themes/vs_code_theme.h"
#include "documents/text_styler.h"
#include "editor_themes/text_theme.h"
#include "editor_themes/theme_files.h"
#include "editor_themes/theme_folder.h"
#include "editor_themes/vs_code_editor_colors.h"
#include "files_on_disk/shown_path.h"
#include "import_export/added_shortcuts.h"
#include "import_export/keybindings_file.h"
#include "import_export/older_export.h"
#include "import_export/reference_program.h"
#include "import_export/theme_object.h"
#include "keyboard_commands.h"
#include "language_editor/existing_language_dialog.h"
#include "settings_pages/theme_choice_page.h"
#include "theme_editor/existing_theme_dialog.h"
#include "theme_editor/theme_editor_window.h"
#include "theme_editor/theme_name_dialog.h"
#include "user_languages/language_key.h"
#include "user_languages/user_language_commands.h"
#include "user_languages/user_languages.h"
#include <QCoreApplication>
#include <QFileInfo>
#include <QMap>
#include <QSettings>

#include <algorithm>
#include <memory>

// --- Version ------------------------------------------------------------
// chrono_text_parts.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: User Defined Languages are a part
// v2.0.195: A file with the whole set of VS Code brings no question
// v2.0.194: The Import window names the program that shortcuts are of (D-009)
// v2.0.193: Three files with shortcuts for Import... in Keyboard Shortcuts
// v2.0.189: Activate theme after import in File > Import...; library 7.1.105
// v2.0.188: Preview in File > Import...; library 7.1.104
// v2.0.187: New: one import and one export for every Chrono program

using chrono::FilePart;

namespace chrono_text {

namespace {

constexpr qsizetype largestStart = 1000;  // bytes; XML starts with a <, JSON with a {

QString text(const char *sentence)
{
    return QCoreApplication::translate("Import", sentence);
}

bool isXml(const QByteArray &content)
{
    return content.left(largestStart).contains('<') && !content.left(content.indexOf('<')).contains('{');
}

// The language with this name in the part of a file; nothing when it is damaged.
std::optional<user_language_file::Entry> languageIn(const QJsonObject &languages, const QString &name)
{
    const auto entries = user_language_file::read(languages.value(name).toString().toUtf8());
    return entries && !entries->empty() ? std::optional(entries->front()) : std::nullopt;
}

// The file that a theme with this shown name had where it comes from.
QString fileNamed(const QString &shown)
{
    const QStringList files = text_themes::names();
    const auto same = std::find_if(files.begin(), files.end(), [&shown](const QString &file) { return text_themes::shownName(file) == shown; });
    return same != files.end() ? *same : theme_folder::fileOf(shown);
}

} // namespace

ChronoTextParts::ChronoTextParts(QSettings &settings, CGeneralProgram &general, Window preferences, Window shortcuts, KeyboardCommands &commands,
                                 TextStyler &styler, UserLanguageCommands &languages, Windows windows)
    : CWindowParts(QStringLiteral("Chrono Text"), &settings, &general, std::move(preferences), std::move(shortcuts))
    , m_commands(commands)
    , m_styler(styler)
    , m_languages(languages)
    , m_windows(std::move(windows))
{
}

bool ChronoTextParts::has(FilePart part) const
{
    return part == FilePart::EditorThemes || part == FilePart::UserLanguages || CWindowParts::has(part);
}

QStringList ChronoTextParts::exportTo(chrono::ExportFile &file, FilePart part)
{
    if (part == FilePart::UserLanguages) {
        QJsonObject languages;
        for (const QString &name : UserLanguages::instance().names())
            languages.insert(name, QString::fromUtf8(m_languages.fileOf(name)));
        file.setUserLanguages(programName(), languages);
        return {};
    }
    if (part != FilePart::EditorThemes)
        return CWindowParts::exportTo(file, part);
    QJsonObject themes;
    QStringList damaged;
    // As the Theme Editor shows them, saved or not.
    const auto unsaved = m_windows.themeEditor() != nullptr ? m_windows.themeEditor()->edited().unsaved() : std::map<QString, std::optional<LayeredTheme>>();
    for (const auto &[name, theme] : unsaved) {
        if (theme)
            themes.insert(text_themes::shownName(name), theme_object::from(*theme));
    }
    for (const QString &name : m_styler.themeNames()) {
        if (unsaved.contains(name))
            continue;
        // The user's own themes, and the shipped ones that the user changed.
        if (!QFileInfo::exists(text_themes::ownFile(name)))
            continue;
        // The whole theme, also when the user's file has only changes: it looks the same on another computer.
        if (const std::optional<LayeredTheme> theme = theme_files::read(text_themes::ownFile(name)))
            themes.insert(text_themes::shownName(name), theme_object::from(*theme));
        else
            damaged.append(text_themes::shownName(name));
    }
    file.setEditorThemes(themes);
    if (damaged.isEmpty())
        return {};
    return {text(QT_TRANSLATE_NOOP("Import", "Not exported, because their theme files are damaged: %1.")).arg(damaged.join(QStringLiteral(", ")))};
}

void ChronoTextParts::update(chrono::ExportFile &file) const
{
    older_export::update(file);
}

void ChronoTextParts::leaveOutDamaged(chrono::ExportFile &file) const
{
    QJsonObject themes = file.editorThemes();
    for (const QString &name : themes.keys()) {
        if (!theme_object::read(themes.value(name).toObject(), theme_folder::fileOf(name)))
            themes.remove(name);
    }
    file.setEditorThemes(themes);
    QJsonObject languages = file.userLanguages(programName());
    for (const QString &name : languages.keys()) {
        if (!languageIn(languages, name))
            languages.remove(name);
    }
    file.setUserLanguages(programName(), languages);
}

std::optional<CFoundFile> ChronoTextParts::findOther(const QString &path, const QByteArray &content) const
{
    CFoundFile found;
    if (const std::optional<keybindings_file::Content> keybindings = keybindings_file::read(content)) {
        found.kind = CFoundFile::Kind::OtherShortcuts;
        found.program = QStringLiteral("VS Code");
        const bool isComplete = keybindings_file::isComplete(*keybindings);
        const auto base = std::make_shared<keybindings_file::Base>(isComplete ? keybindings_file::Base::Complete : keybindings_file::Base::InUse);
        found.shortcuts = [this, base, own = *keybindings] { return keybindings_file::values(own, m_commands, *base); };
        if (isComplete)
            return found;
        found.ask = [this, base](QWidget *over) {
            const std::optional<keybindings_file::Base> answer = keybindings_file::askBase(m_commands, over);
            *base = answer.value_or(*base);
            return answer.has_value();
        };
        return found;
    }
    if (!isXml(content))
        return std::nullopt;
    // The same file can hold more than one of these.
    if (const auto entries = user_language_file::read(content); entries && !entries->empty()) {
        found.kind = CFoundFile::Kind::OtherLanguages;
        found.program = reference_program::name;
        QJsonObject languages;
        for (user_language_file::Entry entry : *entries) {
            entry.language.isForDark = entry.isDark();
            languages.insert(entry.language.name, QString::fromUtf8(user_language_file::write(entry.language, entry.looks)));
        }
        found.content.setUserLanguages(programName(), languages);
    }
    const auto isFirst = [&found] { return found.kind == CFoundFile::Kind::Nothing; };
    if (theme_folder::isTheme(content)) {
        const QString name = QFileInfo(path).completeBaseName();
        if (theme_files::from(content, theme_folder::fileOf(name))) {
            found.content.setEditorThemes({{name, theme_object::ofOlder(content)}});
            if (isFirst()) {
                found.kind = CFoundFile::Kind::OtherTheme;
                found.program = reference_program::name;
                return found;
            }
        }
    }
    if (const std::optional<AddedShortcuts> added = readAddedShortcuts(content)) {
        found.shortcuts = [this, own = *added] { return withAdded(own, m_commands); };
        if (isFirst())
            found.kind = CFoundFile::Kind::OtherShortcuts;
        found.program = reference_program::name;
    }
    return isFirst() ? std::nullopt : std::optional(found);
}

QJsonObject ChronoTextParts::editorThemeOf(const chrono::VsCodeTheme &theme) const
{
    return vs_code_editor_colors::areIn(theme) ? theme_object::from(vs_code_editor_colors::from(theme)) : QJsonObject();
}

bool ChronoTextParts::canPreview(FilePart part) const
{
    return part == FilePart::EditorThemes || CWindowParts::canPreview(part);
}

void ChronoTextParts::preview(const CFoundFile &file, const QList<FilePart> &parts)
{
    // The UI theme comes first: it can change the mode.
    CWindowParts::preview(file, parts);
    std::optional<TextTheme> shown;
    if (const QString name = themeToShow(file, parts); !name.isEmpty())
        shown = layered_theme::complete(*theme_object::read(file.content.editorThemes().value(name).toObject(), theme_folder::fileOf(name)));
    m_styler.showPreview(shown);
}

QString ChronoTextParts::themeToShow(const CFoundFile &file, const QList<FilePart> &parts) const
{
    if (!parts.contains(FilePart::EditorThemes))
        return {};
    const std::optional<chrono::ColourTable> colors = parts.contains(FilePart::UiTheme) ? coloursOf(file) : std::nullopt;
    const TextMode mode = colors ? textModeOf(*colors) : m_styler.mode();
    const bool isDark = mode == TextMode::Dark || mode == TextMode::HighContrastDark;
    const QString chosen = text_themes::savedName(file.content.settings(programName()).value(themeKeyOf(mode)).toString());
    QString best;
    bool isBestDark = false;
    const QJsonObject themes = file.content.editorThemes();
    for (auto each = themes.begin(); each != themes.end(); ++each) {
        const std::optional<LayeredTheme> theme = theme_object::read(each.value().toObject(), theme_folder::fileOf(each.key()));
        if (!theme)
            continue;
        if (fileNamed(each.key()) == chosen)
            return each.key();
        if (best.isEmpty() || (isBestDark != isDark && theme->isDark == isDark)) {
            best = each.key();
            isBestDark = theme->isDark;
        }
    }
    return best;
}

bool ChronoTextParts::prepare(CFoundFile &file, const CChosenParts &chosen)
{
    const bool isFromThemeEditor = chosen.waiting == FilePart::EditorThemes;
    const bool hasThemes = chosen.parts.contains(FilePart::EditorThemes);
    const bool isActivated = chosen.themes == CChosenParts::Themes::Activated;
    // Before anything changes: the one that Preview shows.
    m_toActivate = isActivated ? themeToShow(file, chosen.parts) : QString();
    if (ThemeEditorWindow *editor = m_windows.themeEditor(); editor != nullptr && (hasThemes || chosen.parts.contains(FilePart::Settings))) {
        // An import shows other themes, which the Theme Editor would hide: it closes, unless the import comes from there.
        if (!(isFromThemeEditor ? chosen.isNext || editor->settleChanges() : m_windows.closeThemeEditor()))
            return false;
    }
    if (hasThemes && (isActivated || (chosen.themes == CChosenParts::Themes::Chosen && file.kind == CFoundFile::Kind::VsCodeTheme))) {
        // It is chosen for a mode, which Preferences shows too.
        CSettingsWindow *open = preferences().open();
        if (!(isFromThemeEditor ? m_windows.closePreferences() : open == nullptr || open->settleChanges()))
            return false;
    }
    if (chosen.countsAtOnce(FilePart::Shortcuts) && !m_windows.settleMacros())
        return false;
    if (!CWindowParts::prepare(file, chosen))
        return false;
    if (hasThemes)
        nameThemes(file, chosen.over);
    if (chosen.parts.contains(FilePart::UserLanguages))
        nameLanguages(file, hasThemes, chosen.over);
    return true;
}

QString ChronoTextParts::fileFor(const QString &name, const QStringList &names, QWidget *over)
{
    const theme_folder::NameProblem problem = theme_folder::problemOf(name);
    if (problem == theme_folder::NameProblem::None || problem == theme_folder::NameProblem::Taken)
        return ExistingThemeDialog::fileFor(name, names, over);
    ThemeNameDialog ask(ExistingThemeDialog::tr("Import Theme"), text(QT_TRANSLATE_NOOP("Import", "Import")), name, over);
    return ask.exec() == QDialog::Accepted ? theme_folder::fileOf(ask.name()) : QString();
}

void ChronoTextParts::nameThemes(CFoundFile &file, QWidget *over)
{
    QStringList names = m_styler.themeNames();  // also those that this import adds
    QMap<QString, QString> newNames;
    QJsonObject named;
    QString toActivate;
    const QJsonObject themes = file.content.editorThemes();
    for (auto each = themes.begin(); each != themes.end(); ++each) {
        const QString own = fileFor(each.key(), names, over);
        if (own.isEmpty())
            continue;  // Cancel leaves only this theme out
        named.insert(own, each.value());
        names += own;
        newNames.insert(fileNamed(each.key()), own);
        if (each.key() == m_toActivate)
            toActivate = own;
    }
    m_toActivate = toActivate;  // none when it is left out
    file.content.setEditorThemes(named);
    // The settings of the same file choose the themes by their files.
    QJsonObject settings = file.content.settings(programName());
    for (const TextMode mode : {TextMode::Light, TextMode::Dark, TextMode::HighContrastLight, TextMode::HighContrastDark}) {
        if (const QString before = settings.value(themeKeyOf(mode)).toString(); newNames.contains(before))
            settings.insert(themeKeyOf(mode), newNames.value(before));
    }
    file.content.setSettings(programName(), settings);
}

void ChronoTextParts::nameLanguages(CFoundFile &file, bool hasThemes, QWidget *over) const
{
    QStringList names = UserLanguages::instance().names();  // also those that this import adds
    QJsonObject named;
    QMap<QString, QString> newKeys;
    const QJsonObject languages = file.content.userLanguages(programName());
    for (auto each = languages.begin(); each != languages.end(); ++each) {
        const QString name = ExistingLanguageDialog::nameFor(each.key(), names, over);
        if (name.isEmpty())
            continue;  // Cancel leaves only this language out
        named.insert(name, each.value());
        names += name;
        if (name != each.key())
            newKeys.insert(user_language_key::of(each.key()), user_language_key::of(name));
    }
    file.content.setUserLanguages(programName(), named);
    if (newKeys.isEmpty() || !hasThemes)
        return;
    // The themes that come along have the look of a language by its name.
    QJsonObject themes = file.content.editorThemes();
    for (const QString &name : themes.keys()) {
        std::optional<LayeredTheme> theme = theme_object::read(themes.value(name).toObject(), name);
        if (!theme)
            continue;
        const std::map<QString, LanguageValues> before = std::exchange(theme->languages, {});
        for (const auto &[key, values] : before) {
            if (!newKeys.contains(key))
                theme->languages.insert_or_assign(key, values);
        }
        for (const auto &[key, values] : before) {
            if (newKeys.contains(key))
                theme->languages.insert_or_assign(newKeys.value(key), values);
        }
        if (theme->languages != before)
            themes.insert(name, theme_object::from(*theme));
    }
    file.content.setEditorThemes(themes);
}
void ChronoTextParts::takeLanguages(const CFoundFile &file, QStringList &failed)
{
    const QJsonObject languages = file.content.userLanguages(programName());
    for (const QString &name : languages.keys()) {
        const std::optional<user_language_file::Entry> entry = languageIn(languages, name);
        if (!entry)
            continue;
        // The theme that came along has its look, too, and with it what the theme leaves to its layers.
        const bool isInTheme = file.content.editorThemes().contains(m_languages.themes().shownTheme()) && m_languages.themes().theme().languages.contains(user_language_key::of(name));
        if (m_languages.take(*entry, name, !isInTheme))
            failed += m_languages.unwrittenThemes();
        else
            failed.append(text(QT_TRANSLATE_NOOP("Import", "User Defined Language \"%1\": a file in %2 can't be written")).arg(name, shownPath(UserLanguages::folder())));
    }
}

QStringList ChronoTextParts::take(FilePart part, const CFoundFile &file, const CChosenParts &chosen, QStringList &failed)
{
    if (part == FilePart::UserLanguages) {
        takeLanguages(file, failed);
        return {};
    }
    if (part == FilePart::Settings && chosen.waiting == FilePart::EditorThemes)
        return takeSettingsBesideEditor(file, chosen, failed);
    if (part != FilePart::EditorThemes)
        return CWindowParts::take(part, file, chosen, failed);
    Themes themes;
    const QJsonObject given = file.content.editorThemes();
    for (auto each = given.begin(); each != given.end(); ++each) {
        if (const std::optional<LayeredTheme> theme = theme_object::read(each.value().toObject(), each.key()))
            themes.emplace_back(each.key(), *theme);
    }
    const bool isForItsMode = file.kind == CFoundFile::Kind::VsCodeTheme;
    if (!chosen.countsAtOnce(part)) {
        m_windows.themeEditor()->showImported(themes, isForItsMode);
        return {};
    }
    const Themes saved = save(themes, failed);
    const auto isSaved = [&saved](const QString &file) { return std::any_of(saved.begin(), saved.end(), [&file](const auto &each) { return each.first == file; }); };
    if (!isSaved(m_toActivate))
        m_toActivate.clear();
    if (isForItsMode && chosen.themes == CChosenParts::Themes::Chosen) {
        QMap<TextMode, QString> toChoose;
        for (const auto &[file, theme] : saved)
            toChoose.insert(theme.isDark ? TextMode::Dark : TextMode::Light, file);
        choose(toChoose);
    }
    return {};
}

void ChronoTextParts::activate(QStringList &failed)
{
    // The UI theme comes first: it can change the mode.
    CWindowParts::activate(failed);
    const QString file = std::exchange(m_toActivate, QString());
    if (file.isEmpty())
        return;
    const TextMode mode = m_styler.mode();
    const QString before = m_styler.modeThemes().of(mode);
    choose({{mode, file}});
    if (!isKept(failed))
        choose({{mode, before}});
}
QStringList ChronoTextParts::takeSettingsBesideEditor(CFoundFile file, const CChosenParts &chosen, QStringList &failed)
{
    // Themes that wait in the Theme Editor have no file yet: they are chosen when they are saved, and until then the mode keeps its theme.
    EditedTheme &edited = m_windows.themeEditor()->edited();
    const QStringList waiting = m_styler.themeNames() + (chosen.parts.contains(FilePart::EditorThemes) ? file.content.editorThemes().keys() : QStringList());
    QMap<TextMode, QString> toChoose;
    QJsonObject settings = file.content.settings(programName());
    for (const TextMode mode : {TextMode::Light, TextMode::Dark, TextMode::HighContrastLight, TextMode::HighContrastDark}) {
        const QString name = text_themes::savedName(settings.value(themeKeyOf(mode)).toString());
        if (!waiting.contains(name) || QFileInfo::exists(text_themes::find(name)))
            continue;
        toChoose.insert(mode, name);
        settings.insert(themeKeyOf(mode), m_styler.modeThemes().of(mode));
    }
    file.content.setSettings(programName(), settings);
    const qsizetype before = failed.size();
    const QStringList notes = CWindowParts::take(FilePart::Settings, file, chosen, failed);
    edited.takeKeptChoices();
    if (failed.size() == before)
        edited.chooseWhenSaved(toChoose);
    return notes;
}

ChronoTextParts::Themes ChronoTextParts::save(const Themes &themes, QStringList &failed)
{
    Themes saved;
    for (const auto &[file, theme] : themes) {
        if (theme_files::save(file, theme))
            saved.emplace_back(file, theme);
        else
            failed.append(text(QT_TRANSLATE_NOOP("Import", "Theme \"%1\": the file %2 can't be written")).arg(text_themes::shownName(file), shownPath(text_themes::ownFile(file))));
    }
    if (!saved.empty())
        m_styler.readThemesAgain();
    return saved;
}

void ChronoTextParts::choose(const QMap<TextMode, QString> &themes)
{
    if (themes.isEmpty())
        return;
    with(preferences(), [&themes](CSettingsWindow &window) {
        CImportedSettings settings = window.inUse();
        for (auto each = themes.begin(); each != themes.end(); ++each)
            settings.values.insert(themeKeyOf(each.key()), each.value());
        window.use(settings);
        window.apply();
    });
}

} // namespace chrono_text
