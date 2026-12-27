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

#include "theme_editor/edited_theme.h"

#include "editor_themes/standard_colors.h"
#include "documents/text_styler.h"
#include "editor_themes/theme_files.h"
#include "search_results/found_text.h"
#include "search_results/result_look.h"
#include "settings_pages/theme_choice_page.h"

#include <QFile>
#include <QFileInfo>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// edited_theme.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: User Defined Languages
// v2.0.187: One import and one export for every Chrono program
// v1.3.186: Every part of the text area can differ per language; VS Code themes can be imported and exported
// v1.2.160: Files with clear names and places
// v1.2.155: Changes what the theme itself gives; a color that was switched off comes back until the theme is saved
// v0.2.101: Whether selected text has the color of the theme; a color that is off stays in the file
// v0.2.99: Parts that a theme file doesn't have yet
// v0.1.65: Languages whose styles are derived
// v0.1.62: Rename
// v0.1.61: The user's own themes
// v0.1.60: Initial release

namespace chrono_text {

namespace {

const ThemeStyle *find(const TextTheme &theme, const ThemePart &part)
{
    const LexerTheme *lexer = part.language.isEmpty() ? nullptr : theme.lexer(part.language);
    if (part.isGlobal()) {
        if (lexer != nullptr) {
            const auto own = std::find_if(lexer->globals.begin(), lexer->globals.end(), [&part](const ThemeStyle &style) { return style.name == part.name; });
            if (own != lexer->globals.end())
                return &*own;
        }
        return theme.global(part.name);
    }
    if (lexer == nullptr)
        return nullptr;
    const auto found = std::find_if(lexer->styles.begin(), lexer->styles.end(), [&part](const ThemeStyle &style) { return style.id == part.style; });
    return found == lexer->styles.end() ? nullptr : &*found;
}

template <typename Parts, typename Key>
PartValues valuesIn(const Parts &parts, const Key &key)
{
    const auto found = parts.find(key);
    return found == parts.end() ? PartValues() : found->second;
}

// What a theme gives itself to a part.
PartValues ownIn(const LayeredTheme &theme, const ThemePart &part)
{
    if (!part.language.isEmpty()) {
        const auto language = theme.languages.find(part.language);
        if (language == theme.languages.end())
            return {};
        return part.isGlobal() ? valuesIn(language->second.general, part.name) : valuesIn(language->second.parts, part.style);
    }
    const StandardColor color = standard_colors::named(part.name);
    return color == StandardColor::None ? valuesIn(theme.general, part.name) : valuesIn(theme.standard, color);
}

template <typename Parts, typename Key>
void changeIn(Parts &parts, const Key &key, const std::function<void(PartValues &)> &one)
{
    PartValues &values = parts[key];
    one(values);
    if (values.isEmpty())
        parts.erase(key);
}

void changeIn(LayeredTheme &theme, const ThemePart &part, const std::function<void(PartValues &)> &one)
{
    if (!part.language.isEmpty()) {
        LanguageValues &language = theme.languages[part.language];
        if (part.isGlobal())
            changeIn(language.general, part.name, one);
        else
            changeIn(language.parts, part.style, one);
        if (language.isEmpty())
            theme.languages.erase(part.language);
    } else if (const StandardColor color = standard_colors::named(part.name); color != StandardColor::None) {
        changeIn(theme.standard, color, one);
    } else {
        changeIn(theme.general, part.name, one);
    }
}

std::optional<QColor> PartValues::*memberOf(part_colors::Kind kind)
{
    return kind == part_colors::Text ? &PartValues::text : kind == part_colors::Border ? &PartValues::border : &PartValues::background;
}

} // namespace

ThemePart normalText(const QString &language)
{
    return {language, 0, QStringLiteral("Default Style")};
}

ThemePart selectedText()
{
    return {{}, 0, QStringLiteral("Selected text colour")};
}

bool canBeOfOneLanguage(const QString &name)
{
    return name != all_styles::overrideName && standard_colors::named(name) == StandardColor::None && !name.startsWith(QLatin1String("Tab color "))
           && !name.startsWith(QLatin1String("Active tab ")) && !name.startsWith(QLatin1String("Inactive tab")) && !name.startsWith(QLatin1String("Find status"));
}

std::optional<QColor> colorWithout(const TextTheme &theme, const ThemePart &part, part_colors::Kind kind)
{
    if (kind == part_colors::Border)
        return std::nullopt;  // no frame
    if (part.isGlobal())
        return part_colors::without(part.language.isEmpty() ? theme : theme.of(part.language), part.name, kind);
    // The line with the caret in the search results: its letters have the colors of what they are.
    if (part.language == result_look::language && part.style == result_style::currentLine && kind == part_colors::Text)
        return std::nullopt;
    const TextTheme shown = theme.of(part.language);
    return kind == part_colors::Text ? shown.normalText() : shown.normalBackground();
}

EditedTheme::EditedTheme(TextStyler &styler, QSettings &settings, QObject *parent)
    : QObject(parent)
    , m_styler(styler)
    , m_settings(settings)
    , m_changes(styler)
    , m_savedAll(styler.allStyles())
{
    m_changes.setTellChanged([this] { emit changed(); });
    open(styler.themeInUse());
}

void EditedTheme::open(const QString &name)
{
    revert();
    m_name = name;
    m_styler.showEdited(m_name);
    emit changed();
}

void EditedTheme::close()
{
    m_styler.showEdited(std::nullopt);
}

const TextTheme &EditedTheme::theme()
{
    return m_changes.theme(m_name);
}

bool EditedTheme::isDamaged()
{
    return m_changes.isDamaged(m_name);
}

const LayeredTheme &EditedTheme::layers()
{
    return m_changes.layers(m_name);
}

PartValues EditedTheme::own(const ThemePart &part)
{
    return ownIn(layers(), part);
}

bool EditedTheme::hasOwnColor(const ThemePart &part, part_colors::Kind kind)
{
    return (own(part).*memberOf(kind)).has_value();
}

std::optional<QColor> EditedTheme::colorAbove(const ThemePart &part, part_colors::Kind kind)
{
    std::optional<QColor> above;
    if (!part.isGlobal())
        above = layered_theme::above(layers(), part.language, part.style, memberOf(kind));
    else if (!part.language.isEmpty())
        above = ownIn(layers(), part.in({})).*memberOf(kind);
    if (!above && part.isGlobal())
        above = ownIn(layered_theme::root(layers().isDark), part.in({})).*memberOf(kind);
    return above ? above : colorWithout(theme(), part, kind);
}

const ThemeStyle *EditedTheme::style(const ThemePart &part)
{
    return find(theme(), part);
}

void EditedTheme::change(const ThemePart &part, const std::function<void(PartValues &)> &one)
{
    if (isDamaged())
        return;
    LayeredTheme changedTheme = layers();
    changeIn(changedTheme, part, one);
    m_changes.change(m_name, changedTheme);
    emit changed();
}

void EditedTheme::setColor(const ThemePart &part, part_colors::Kind kind, const QColor &color)
{
    change(part, [&](PartValues &values) { values.*memberOf(kind) = color; });
}

void EditedTheme::switchOn(const ThemePart &part, const std::vector<part_colors::Kind> &kinds, const QColor &start)
{
    std::vector<std::pair<part_colors::Kind, QColor>> colors;
    for (const part_colors::Kind kind : kinds) {
        const auto before = std::find_if(m_switchedOff.begin(), m_switchedOff.end(), [&](const auto &one) { return std::get<0>(one) == part && std::get<1>(one) == kind; });
        colors.emplace_back(kind, before != m_switchedOff.end() ? std::get<2>(*before) : colorAbove(part, kind).value_or(start));
        if (before != m_switchedOff.end())
            m_switchedOff.erase(before);
    }
    change(part, [&colors](PartValues &values) {
        for (const auto &[kind, color] : colors)
            values.*memberOf(kind) = color;
    });
}

void EditedTheme::switchOff(const ThemePart &part, const std::vector<part_colors::Kind> &kinds)
{
    const PartValues before = own(part);
    for (const part_colors::Kind kind : kinds) {
        if (const std::optional<QColor> &color = before.*memberOf(kind))
            m_switchedOff.emplace_back(part, kind, *color);
    }
    change(part, [&kinds](PartValues &values) {
        for (const part_colors::Kind kind : kinds)
            (values.*memberOf(kind)).reset();
    });
}

const AllStyles &EditedTheme::allStyles() const
{
    return m_styler.allStyles();
}

void EditedTheme::setAllStyles(const AllStyles &styles)
{
    m_styler.setAllStyles(styles);
    emit changed();
}

bool EditedTheme::hasChanges() const
{
    return m_changes.hasChanges() || hasImportedToChoose() || m_styler.allStyles() != m_savedAll || (m_selectionBefore && *m_selectionBefore != m_styler.look().hasOwnSelectionColor);
}

bool EditedTheme::hasSelectionColor()
{
    // That of a theme that needs it, or the choice for every theme.
    return m_styler.look().hasOwnSelectionColor || layers().hasSelectionText.value_or(false);
}

void EditedTheme::setSelectionColor(bool isOn)
{
    if (isOn == hasSelectionColor())
        return;
    if (!isOn && layers().hasSelectionText.value_or(false)) {
        LayeredTheme changedTheme = layers();
        changedTheme.hasSelectionText = false;
        m_changes.change(m_name, changedTheme);
        emit changed();
    }
    TextLook look = m_styler.look();
    if (look.hasOwnSelectionColor == isOn)
        return;
    if (!m_selectionBefore)
        m_selectionBefore = look.hasOwnSelectionColor;
    look.hasOwnSelectionColor = isOn;
    m_styler.setLook(look);
    emit changed();
}

void EditedTheme::keepChoices()
{
    m_savedAll = m_styler.allStyles();
    all_styles::keep(m_settings, m_savedAll);
    if (m_selectionBefore)
        keepSelectionColor(m_settings, m_styler.look());
    m_selectionBefore.reset();
}

QStringList EditedTheme::save()
{
    // All or nothing: the values for all styles are not kept when the theme can't be written.
    const QStringList failed = m_changes.save();
    if (failed.isEmpty()) {
        useImported();
        keepChoices();
        m_switchedOff.clear();
    }
    emit changed();
    return failed;
}

void EditedTheme::revert()
{
    m_changes.revert();
    if (hasImported()) {
        m_imported.clear();
        m_forTheirModes.clear();
        m_toChoose.clear();
        m_name = m_beforeImport;
        m_styler.showEdited(m_name);
    }
    m_switchedOff.clear();
    m_styler.setAllStyles(m_savedAll);
    if (m_selectionBefore) {
        TextLook look = m_styler.look();
        look.hasOwnSelectionColor = *m_selectionBefore;
        m_styler.setLook(look);
    }
    m_selectionBefore.reset();
    emit changed();
}

bool EditedTheme::canBeRestored()
{
    return m_changes.canBeRestored(m_name);
}

void EditedTheme::restore()
{
    m_changes.restore(m_name);
    m_switchedOff.clear();
    emit changed();
}

void EditedTheme::takeKeptChoices()
{
    m_savedAll = m_styler.allStyles();
    m_selectionBefore.reset();
    emit changed();
}

void EditedTheme::showImported(const QString &fileName, const LayeredTheme &theme, bool isForItsMode)
{
    if (!hasImported())
        m_beforeImport = m_name;
    m_imported.removeOne(fileName);
    m_imported.append(fileName);
    m_forTheirModes.removeOne(fileName);
    if (isForItsMode)
        m_forTheirModes.append(fileName);
    m_switchedOff.clear();
    if (QFileInfo::exists(text_themes::find(fileName)))
        m_changes.change(fileName, theme);
    else
        m_changes.add(fileName, theme);
    m_name = fileName;
    m_styler.showEdited(m_name);
    emit changed();
}

ModeThemes EditedTheme::modesWithImported() const
{
    ModeThemes modes = m_styler.modeThemes();
    for (auto each = m_toChoose.begin(); each != m_toChoose.end(); ++each)
        modes.set(each.key(), each.value());
    for (const QString &name : m_forTheirModes)
        (m_changes.isDark(name) ? modes.dark : modes.light) = name;
    return modes;
}

bool EditedTheme::hasImportedToChoose() const
{
    return modesWithImported() != m_styler.modeThemes();
}
void EditedTheme::useImported()
{
    if (!hasImported())
        return;
    const ModeThemes modes = modesWithImported();
    m_imported.clear();
    m_forTheirModes.clear();
    m_toChoose.clear();
    if (modes != m_styler.modeThemes())
        keepModeThemes(m_settings, modes);
    m_styler.readThemesAgain();
    m_styler.setModeThemes(modes);
}

bool EditedTheme::saveAs(const QString &fileName)
{
    if (isDamaged() || !theme_files::save(fileName, LayeredTheme(layers())))
        return false;
    keepChoices();
    openAgain(fileName);
    return true;
}

bool EditedTheme::makeNew(const QString &fileName, bool isDark)
{
    LayeredTheme theme;
    theme.isDark = isDark;
    if (!theme_files::save(fileName, theme))
        return false;
    openAgain(fileName);
    return true;
}

void EditedTheme::openAgain(const QString &name)
{
    m_changes.revert();
    m_imported.clear();
    m_forTheirModes.clear();
    m_toChoose.clear();
    m_styler.readThemesAgain();
    open(name);
}

bool EditedTheme::rename(const QString &fileName)
{
    const QString before = m_name;
    if (fileName == before)
        return true;
    if (ThemeChanges::hasDefault(before) || (!m_changes.isNew(before) && !QFile::rename(text_themes::ownFile(before), text_themes::ownFile(fileName))))
        return false;
    m_name = fileName;
    m_changes.rename(before, fileName);
    std::replace(m_imported.begin(), m_imported.end(), before, fileName);
    std::replace(m_forTheirModes.begin(), m_forTheirModes.end(), before, fileName);
    std::replace(m_toChoose.begin(), m_toChoose.end(), before, fileName);
    renameKeptTheme(m_settings, before, fileName);
    m_styler.renameTheme(before, fileName);
    emit changed();
    return true;
}

bool EditedTheme::remove()
{
    const QString file = text_themes::ownFile(m_name);
    if (ThemeChanges::hasDefault(m_name) || (QFileInfo::exists(file) && !QFile::remove(file)))
        return false;
    ModeThemes modes = m_styler.modeThemes();
    ModeThemes defaults;
    for (std::size_t mode = 0; mode < modes.all().size(); ++mode) {
        if (*modes.all()[mode] == m_name)
            *modes.all()[mode] = *defaults.all()[mode];
    }
    forgetTheme(m_settings, m_name);
    m_styler.setModeThemes(modes);
    openAgain(m_styler.themeInUse());
    return true;
}

} // namespace chrono_text
