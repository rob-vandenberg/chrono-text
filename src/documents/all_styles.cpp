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

#include "documents/all_styles.h"

#include <QSettings>

// --- Version ------------------------------------------------------------
// all_styles.cpp 0.1.58

// --- Version history ----------------------------------------------------
// v0.1.58: Initial release

namespace chrono_text {

namespace {

constexpr int boldBit = 1;
constexpr int italicBit = 2;
constexpr int underlineBit = 4;
const QString defaultName = QStringLiteral("Default Style");

// Calls `one` for every tick box with its name in the settings.
template <typename Styles, typename One>
void forEach(Styles &styles, One one)
{
    one("text-color", styles.hasForeground);
    one("background-color", styles.hasBackground);
    one("font", styles.hasFont);
    one("size", styles.hasSize);
    one("bold", styles.isBold);
    one("italic", styles.isItalic);
    one("underline", styles.isUnderlined);
}

QString keyOf(const char *name)
{
    return QStringLiteral("editor/all-styles-") + QLatin1String(name);
}

// A value that the override doesn't have: the Default Style keeps its own, and the other styles take that of the Default Style.
void replace(ThemeStyle &style, const ThemeStyle &by, const AllStyles &styles, bool isDefault)
{
    if (styles.hasForeground && (by.foreground || !isDefault))
        style.foreground = by.foreground;
    if (styles.hasBackground && (by.background || !isDefault))
        style.background = by.background;
    if (styles.hasFont && (!by.fontName.isEmpty() || !isDefault))
        style.fontName = by.fontName;
    if (styles.hasSize && (by.fontSize || !isDefault))
        style.fontSize = by.fontSize;
    const int bits = (styles.isBold ? boldBit : 0) | (styles.isItalic ? italicBit : 0) | (styles.isUnderlined ? underlineBit : 0);
    if (isDefault || style.fontStyle)  // without its own, a style follows the Default Style
        style.fontStyle = (style.fontStyle.value_or(0) & ~bits) | (by.fontStyle.value_or(0) & bits);
}

} // namespace

namespace all_styles {

AllStyles kept(const QSettings *settings)
{
    AllStyles styles;
    if (settings != nullptr)
        forEach(styles, [settings](const char *name, bool &value) { value = settings->value(keyOf(name), value).toBool(); });
    return styles;
}

void keep(QSettings &settings, const AllStyles &styles)
{
    forEach(styles, [&settings](const char *name, bool value) { settings.setValue(keyOf(name), value); });
}

TextTheme applied(TextTheme theme, const AllStyles &styles)
{
    const ThemeStyle *found = theme.global(overrideName);
    if (found == nullptr || styles == AllStyles())
        return theme;
    const ThemeStyle by = *found;
    const ThemeStyle *base = theme.global(defaultName);
    const ThemeStyle before = base == nullptr ? ThemeStyle() : *base;
    for (ThemeStyle &style : theme.globals) {
        if (style.name == defaultName) {
            replace(style, by, styles, true);
        } else if (style.id != 0) {
            // The line numbers and the like follow the Default Style as it was.
            if (!style.foreground)
                style.foreground = before.foreground;
            if (!style.background)
                style.background = before.background;
            if (style.fontName.isEmpty())
                style.fontName = before.fontName;
            if (!style.fontSize)
                style.fontSize = before.fontSize;
            if (!style.fontStyle)
                style.fontStyle = before.fontStyle.value_or(0);
        }
    }
    for (LexerTheme &lexer : theme.lexers) {
        for (ThemeStyle &style : lexer.styles)
            replace(style, by, styles, false);
    }
    return theme;
}

} // namespace all_styles

} // namespace chrono_text
