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

#include "documents/derived_styles.h"
#include "documents/own_parts.h"
#include "documents/text_styler.h"
#include "documents/theme_folder.h"
#include "search_results/found_text.h"
#include "search_results/result_look.h"
#include "settings_pages/colors_page.h"

#include <QFile>
#include <QFileInfo>

// --- Version ------------------------------------------------------------
// edited_theme.cpp 0.2.101

// --- Version history ----------------------------------------------------
// v0.2.101: Whether selected text has the color of the theme; a color that is off stays in the file
// v0.2.99: Parts that a theme file doesn't have yet
// v0.1.65: Languages whose styles are derived
// v0.1.62: Rename
// v0.1.61: The user's own themes
// v0.1.60: Initial release

namespace chrono_text {

namespace {

ThemeStyle *find(TextTheme &theme, const ThemePart &part)
{
    if (part.language.isEmpty()) {
        for (ThemeStyle &style : theme.globals) {
            if (style.name == part.name)
                return &style;
        }
        return nullptr;
    }
    for (LexerTheme &lexer : theme.lexers) {
        if (lexer.name != part.language)
            continue;
        for (ThemeStyle &style : lexer.styles) {
            if (style.id == part.style)
                return &style;
        }
    }
    return nullptr;
}

// One of the two colors, as the theme has it, and whether it counts.
struct Color {
    std::optional<QColor> ThemeStyle::*written;
    int bit;
};

// Gives a color of the default style to the styles that follow it.
void takeAlong(TextTheme &theme, const TextTheme &start, const ThemeStyle &before, const ThemeStyle &after, const Color &color)
{
    const ThemeStyle *first = start.global(before.name);
    if (before.*color.written == after.*color.written || first == nullptr)
        return;
    for (std::size_t lexer = 0; lexer < theme.lexers.size(); ++lexer) {
        for (std::size_t index = 0; index < theme.lexers[lexer].styles.size(); ++index) {
            ThemeStyle &style = theme.lexers[lexer].styles[index];
            // A theme keeps its styles and their order while it is edited.
            const bool wasSame = start.lexers[lexer].styles[index].*color.written == first->*color.written;
            if ((style.countedColours & color.bit) == 0 || !wasSame || style.*color.written != before.*color.written)
                continue;
            style.*color.written = after.*color.written;
            style.countColours();
        }
    }
}

// A color that the theme never had, switched on and off again without a choice, leaves nothing behind.
void dropUnchosen(const TextTheme &theme, const ThemeStyle *start, const ThemePart &part, ThemeStyle &style, const Color &color)
{
    if ((style.countedColours & color.bit) != 0 || (start != nullptr && (start->*color.written).has_value()) || !(style.*color.written).has_value()
        || style.*color.written != colorWithout(theme, part, static_cast<part_colors::Kind>(color.bit)))
        return;
    (style.*color.written).reset();
    style.countedColours |= (start == nullptr ? ThemeStyle() : *start).countedColours & color.bit;
    style.countColours();
}

} // namespace

ThemePart normalText()
{
    return {{}, 0, QStringLiteral("Default Style")};
}

ThemePart selectedText()
{
    return {{}, 0, QStringLiteral("Selected text colour")};
}

std::optional<QColor> colorWithout(const TextTheme &theme, const ThemePart &part, part_colors::Kind kind)
{
    if (part.language.isEmpty())
        return part_colors::without(theme, part.name, kind);
    // The line with the caret in the search results: its letters have the colors of what they are.
    if (part.language == result_look::language && part.style == result_style::currentLine && kind == part_colors::Text)
        return std::nullopt;
    return kind == part_colors::Text ? theme.normalText() : theme.normalBackground();
}

EditedTheme::EditedTheme(TextStyler &styler, QSettings &settings, QObject *parent)
    : QObject(parent)
    , m_styler(styler)
    , m_settings(settings)
    , m_changes(styler)
    , m_savedAll(styler.allStyles())
{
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

const ThemeStyle *EditedTheme::style(const ThemePart &part)
{
    return find(const_cast<TextTheme &>(theme()), part);
}

void EditedTheme::change(const ThemePart &part, const std::function<void(ThemeStyle &)> &one)
{
    TextTheme changedTheme = theme();
    if (isDamaged())
        return;
    const bool isOurs = part.language.isEmpty() && own_parts::find(part.name) != nullptr;
    if (isOurs && changedTheme.global(part.name) == nullptr) {
        changedTheme.globals.emplace_back();
        changedTheme.globals.back().name = part.name;
    }
    ThemeStyle *style = find(changedTheme, part);
    if (style == nullptr)
        return;
    const ThemeStyle before = *style;
    one(*style);
    style->countColours();
    const ThemeStyle after = *style;
    if (part == normalText()) {
        takeAlong(changedTheme, m_changes.start(m_name), before, after, {&ThemeStyle::writtenForeground, 1});
        takeAlong(changedTheme, m_changes.start(m_name), before, after, {&ThemeStyle::writtenBackground, 2});
    }
    const ThemeStyle *start = find(const_cast<TextTheme &>(m_changes.start(m_name)), part);
    dropUnchosen(changedTheme, start, part, *style, {&ThemeStyle::writtenForeground, 1});
    dropUnchosen(changedTheme, start, part, *style, {&ThemeStyle::writtenBackground, 2});
    if (isOurs && !style->writtenForeground && !style->writtenBackground && start == nullptr)
        std::erase_if(changedTheme.globals, [&part](const ThemeStyle &each) { return each.name == part.name; });
    derived_styles::follow(changedTheme, m_changes.start(m_name), part.language);
    m_changes.change(m_name, changedTheme);
    emit changed();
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
    return m_changes.hasChanges() || m_styler.allStyles() != m_savedAll || (m_selectionBefore && *m_selectionBefore != hasSelectionColor());
}

bool EditedTheme::hasSelectionColor() const
{
    return m_styler.look().hasOwnSelectionColor;
}

void EditedTheme::setSelectionColor(bool isOn)
{
    if (isOn == hasSelectionColor())
        return;
    if (!m_selectionBefore)
        m_selectionBefore = hasSelectionColor();
    TextLook look = m_styler.look();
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
    if (failed.isEmpty())
        keepChoices();
    emit changed();
    return failed;
}

void EditedTheme::revert()
{
    m_changes.revert();
    m_styler.setAllStyles(m_savedAll);
    if (m_selectionBefore)
        setSelectionColor(*m_selectionBefore);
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
    emit changed();
}

std::optional<QByteArray> EditedTheme::text()
{
    return m_changes.text(m_name);
}

bool EditedTheme::saveAs(const QString &fileName)
{
    const std::optional<QByteArray> written = text();
    if (!written || !theme_folder::write(text_themes::ownFile(fileName), *written))
        return false;
    keepChoices();
    openAgain(fileName);
    return true;
}

void EditedTheme::openAgain(const QString &name)
{
    m_changes.revert();
    m_styler.readThemesAgain();
    open(name);
}

bool EditedTheme::rename(const QString &fileName)
{
    const QString before = m_name;
    if (fileName == before)
        return true;
    if (ThemeChanges::hasDefault(before) || !QFile::rename(text_themes::ownFile(before), text_themes::ownFile(fileName)))
        return false;
    m_name = fileName;
    m_changes.rename(before, fileName);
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
    if (modes.light == m_name)
        modes.light = text_themes::lightDefault;
    if (modes.dark == m_name)
        modes.dark = text_themes::darkDefault;
    forgetTheme(m_settings, m_name);
    m_styler.setModeThemes(modes);
    openAgain(m_styler.themeInUse());
    return true;
}

} // namespace chrono_text
