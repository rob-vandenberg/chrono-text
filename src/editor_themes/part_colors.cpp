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

#include "editor_themes/part_colors.h"
#include "editor_themes/layered_theme.h"
#include "editor_themes/own_parts.h"
#include "editor_themes/text_theme.h"

#include <QStringList>

#include <map>

// --- Version ------------------------------------------------------------
// part_colors.cpp 1.2.164

// --- Version history ----------------------------------------------------
// v1.2.164: No color of the text stands in the code: it comes from the root editor themes
// v1.2.160: Files with clear names and places
// v1.2.155: A color that no layer of the theme has is off
// v1.0.142: A margin without a background of its own has that of the margin in the program's own theme
// v0.2.101: Initial release

namespace chrono_text {

namespace part_colors {

namespace {

std::optional<QColor> colorIn(const TextTheme &theme, const QString &name, Kind kind)
{
    const ThemeStyle *style = theme.global(name);
    if (style == nullptr)
        return std::nullopt;
    return kind == Text ? style->foreground : style->background;
}

const TextTheme &standardTheme(bool isDark)
{
    static const TextTheme light = text_themes::read(text_themes::shippedFile(text_themes::lightDefault)).value_or(TextTheme());
    static const TextTheme dark = text_themes::read(text_themes::shippedFile(text_themes::darkDefault)).value_or(TextTheme());
    return isDark ? dark : light;
}

// The color that shows there now, whether it is on or off.
std::optional<QColor> shown(const TextTheme &theme, const QString &name, Kind kind)
{
    const std::optional<QColor> own = colorIn(theme, name, kind);
    return own ? own : without(theme, name, kind);
}

std::optional<QColor> textWithout(const TextTheme &theme, const QString &name)
{
    // These stand among letters of every color, and have the color of those.
    static const QStringList asTheLetters{QStringLiteral("Selected text colour"), QStringLiteral("Brace highlight style"), QStringLiteral("Bad brace colour"),
                                          QStringLiteral("White space symbol"), QStringLiteral("EOL custom color"), QStringLiteral("Non-printing characters custom color")};
    if (asTheLetters.contains(name))
        return std::nullopt;
    if (name == QLatin1String("Caret colour") || name == QLatin1String("Multi-edit carets color") || name == QLatin1String("Edge colour"))
        return standard(theme, name, Text);
    if (name == QLatin1String("Fold active"))
        return theme.textOf(QStringLiteral("Fold"));
    if (name == QLatin1String("URL hovered"))
        return own_parts::text(theme, own_parts::links);
    // The second color of the margin, which is a background.
    if (name == QLatin1String("Fold margin"))
        return marginBackground(name, theme.normalBackground(), theme.normalText(), Text);
    return theme.normalText();
}

std::optional<QColor> backgroundWithout(const TextTheme &theme, const QString &name)
{
    if (name == QLatin1String("Selected text colour") || name == QLatin1String("Multi-selected text color"))
        return standard(theme, name, Background);
    // The tab in front has another color than the others.
    if (name.startsWith(QLatin1String("Tab color ")))
        return std::nullopt;
    if (name == QLatin1String("Fold")) {
        // Two colors, dot by dot, when they differ.
        const std::optional<QColor> one = shown(theme, QStringLiteral("Fold margin"), Background);
        return one == shown(theme, QStringLiteral("Fold margin"), Text) ? one : std::nullopt;
    }
    if (name.startsWith(QLatin1String("Change History ")) && name != QLatin1String("Change History margin"))
        return shown(theme, QStringLiteral("Change History margin"), Background);
    static const QStringList margins{QStringLiteral("Line number margin"), QStringLiteral("Bookmark margin"), QStringLiteral("Change History margin"),
                                     QStringLiteral("Fold margin")};
    if (margins.contains(name))
        return marginBackground(name, theme.normalBackground(), theme.normalText());
    return theme.normalBackground();
}

} // namespace

bool isDark(const QColor &background, const QColor &text)
{
    return background.lightnessF() < text.lightnessF();
}

QColor ofRoot(const TextTheme &theme, const QString &name, Kind kind)
{
    const std::map<QString, PartValues> &root = layered_theme::root(isDark(theme.normalBackground(), theme.normalText())).general;
    const auto part = root.find(name);
    const std::optional<QColor> color = part == root.end() ? std::nullopt : kind == Text ? part->second.text : part->second.background;
    return color.value_or(kind == Text ? theme.normalText() : theme.normalBackground());
}

QColor marginBackground(const QString &margin, const QColor &textBackground, const QColor &textColor, Kind kind)
{
    return colorIn(standardTheme(isDark(textBackground, textColor)), margin, kind).value_or(textBackground);
}

bool isOff(const ThemeStyle &style, Kind kind)
{
    return (style.countedColours & kind) == 0;
}

bool isOff(const TextTheme &theme, const QString &name, Kind kind)
{
    const ThemeStyle *style = theme.global(name);
    return style != nullptr && isOff(*style, kind);
}

QColor standard(const TextTheme &theme, const QString &name, Kind kind)
{
    const TextTheme &from = standardTheme(isDark(theme.normalBackground(), theme.normalText()));
    return colorIn(from, name, kind).value_or(theme.normalText());
}

std::optional<QColor> without(const TextTheme &theme, const QString &name, Kind kind)
{
    if (own_parts::find(name) != nullptr)
        return kind == Text ? own_parts::textWithout(theme, name) : own_parts::backgroundWithout(theme, name);
    return kind == Text ? textWithout(theme, name) : backgroundWithout(theme, name);
}

} // namespace part_colors

} // namespace chrono_text
