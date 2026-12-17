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

#include "documents/line_height.h"

#include <QSettings>

// --- Version ------------------------------------------------------------
// text_font.cpp 0.2.115

// --- Version history ----------------------------------------------------
// v0.2.115: Initial release

namespace chrono_text {

namespace {

const QString familyKey = QStringLiteral("editor/font-family");
const QString sizeKey = QStringLiteral("editor/font-size");
const QString lineHeightKey = QStringLiteral("editor/line-height");
const QString themesDecideKey = QStringLiteral("editor/themes-choose-font");
constexpr int smallestSize = 1;
constexpr int largestSize = 99;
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
    if (const int size = settings->value(sizeKey).toInt(&isNumber); isNumber && size >= smallestSize && size <= largestSize)
        font.size = size;
    if (const int percent = settings->value(lineHeightKey).toInt(&isNumber); isNumber && percent >= line_height::least && percent <= line_height::most)
        font.lineHeight = percent;
    font.themesDecide = settings->value(themesDecideKey, font.themesDecide).toBool();
    return font;
}

void keep(QSettings &settings, const TextFont &font)
{
    settings.setValue(familyKey, font.family);
    settings.setValue(sizeKey, font.size);
    settings.setValue(lineHeightKey, font.lineHeight);
    settings.setValue(themesDecideKey, font.themesDecide);
}

TextTheme applied(TextTheme theme, const TextFont &font)
{
    if (font.themesDecide) {
        for (ThemeStyle &style : theme.globals) {
            if (style.name != defaultName)
                continue;
            if (style.fontName.isEmpty())
                style.fontName = font.family;
            if (style.fontSize.value_or(0) <= 0)
                style.fontSize = font.size;
            if (!style.lineHeight)
                style.lineHeight = font.lineHeight;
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
            style.lineHeight = font.lineHeight;
    }
    for (LexerTheme &lexer : theme.lexers) {
        for (ThemeStyle &style : lexer.styles)
            take(style);
    }
    return theme;
}

} // namespace text_font

} // namespace chrono_text
