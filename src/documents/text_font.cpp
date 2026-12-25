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

#include "documents/text_font.h"

#include "documents/line_spacing.h"
#include "documents/text_styler.h"
#include "printing/print_settings.h"

#include <QSettings>

#include <algorithm>

// --- Version ------------------------------------------------------------
// text_font.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: The font of MS-DOS Style comes from the root theme
// v1.3.179: completed: what normal text lacks is that of Preferences, before the values for all styles
// v1.0.148: Line spacing (editor/line-spacing) in place of line height; ofTheme says what the theme in use sets itself
// v1.0.147: A kept size is limited to 4 to 72 points, those of the Font size field
// v0.2.116: Cascadia Mono at first; a font of the theme that is missing becomes that of Settings; whether the lists show only monospaced fonts
// v0.2.115: Initial release

namespace chrono_text {

namespace {

const QString familyKey = QStringLiteral("editor/font-family");
const QString sizeKey = QStringLiteral("editor/font-size");
const QString lineSpacingKey = QStringLiteral("editor/line-spacing");  // editor/line-height of before is not read
const QString themesDecideKey = QStringLiteral("editor/themes-choose-font");
const QString onlyMonospacedKey = QStringLiteral("editor/only-monospaced-fonts");
const QString defaultName = QStringLiteral("Default Style");

} // namespace

namespace text_font {

TextFont kept(const QSettings *settings)
{
    TextFont font;
    if (settings == nullptr)
        return font;
    if (const QString family = settings->value(familyKey).toString().trimmed(); !family.isEmpty())
        font.family = family;
    bool isNumber = false;
    // A size of before, outside the limits of the field, becomes the nearest one: the field always shows the size in use.
    if (const int size = settings->value(sizeKey).toInt(&isNumber); isNumber && size > 0)
        font.size = std::clamp(size, PrintSettings::leastSize, PrintSettings::mostSize);
    if (const int pixels = settings->value(lineSpacingKey).toInt(&isNumber); isNumber && pixels >= line_spacing::least && pixels <= line_spacing::most)
        font.lineSpacing = pixels;
    font.themesDecide = settings->value(themesDecideKey, font.themesDecide).toBool();
    return font;
}

void keep(QSettings &settings, const TextFont &font)
{
    settings.setValue(familyKey, font.family);
    settings.setValue(sizeKey, font.size);
    settings.setValue(lineSpacingKey, font.lineSpacing);
    settings.setValue(themesDecideKey, font.themesDecide);
}

bool onlyMonospaced(const QSettings *settings)
{
    return settings == nullptr || settings->value(onlyMonospacedKey, true).toBool();
}

void keepOnlyMonospaced(QSettings &settings, bool isOn)
{
    settings.setValue(onlyMonospacedKey, isOn);
}

TextTheme completed(TextTheme theme, const TextFont &font)
{
    for (ThemeStyle &style : theme.globals) {
        if (style.name != defaultName)
            continue;
        if (style.fontName.isEmpty())
            style.fontName = font.family;
        if (style.fontSize.value_or(0) <= 0)
            style.fontSize = font.size;
        if (!style.lineSpacing)
            style.lineSpacing = font.lineSpacing;
    }
    return theme;
}

TextTheme applied(TextTheme theme, const TextFont &font)
{
    if (font.themesDecide) {
        // A font that isn't on this computer, as Consolas, is that of Settings.
        const auto present = [&font](ThemeStyle &style) {
            if (!style.fontName.isEmpty() && !style.hasFontOfProgram)
                style.fontName = availableFont(style.fontName, font.family);
        };
        for (ThemeStyle &style : theme.globals)
            present(style);
        for (LexerTheme &lexer : theme.lexers) {
            for (ThemeStyle &style : lexer.styles)
                present(style);
        }
        return theme;
    }
    const auto take = [&font](ThemeStyle &style) {
        style.fontName = font.family;
        style.fontSize = font.size;
    };
    for (ThemeStyle &style : theme.globals) {
        take(style);
        if (style.name == defaultName)
            style.lineSpacing = font.lineSpacing;
    }
    for (LexerTheme &lexer : theme.lexers) {
        for (ThemeStyle &style : lexer.styles)
            take(style);
    }
    return theme;
}

ThemeValues ofTheme(const TextTheme &theme)
{
    ThemeValues values;
    const ThemeStyle *normal = theme.global(defaultName);
    if (normal == nullptr)
        return values;
    if (const QString installed = installedFont(normal->fontName); !installed.isEmpty())
        values.family = installed;
    if (normal->fontSize.value_or(0) > 0)
        values.size = std::clamp(*normal->fontSize, PrintSettings::leastSize, PrintSettings::mostSize);
    values.lineSpacing = normal->lineSpacing;
    return values;
}

} // namespace text_font

} // namespace chrono_text
