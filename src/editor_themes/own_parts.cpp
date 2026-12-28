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

#include "editor_themes/own_parts.h"

#include "editor_themes/part_colors.h"
#include "editor_themes/text_theme.h"
#include "chrono/look/window_colours.h"
#include "chrono_library.h"

#include <algorithm>

// --- Version ------------------------------------------------------------
// own_parts.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.2.164: No color of the text stands in the code: it comes from the root editor themes
// v1.2.160: Files with clear names and places
// v1.1.153: Without colours in the theme: the list as every list, the box as a tooltip
// v0.2.101: The colors of a part that is switched off
// v0.2.99: Initial release

namespace chrono_text {

namespace {

// They have their colours in every root theme.
bool isInRoot(const QString &name)
{
    return name == own_parts::bookmarkSign || name.startsWith(QLatin1String("Compare "));
}

} // namespace

namespace own_parts {

const QString bookmarkSign = QStringLiteral("Bookmark sign");
const QString hiddenArrows = QStringLiteral("Hidden lines arrows");
const QString foldedLine = QStringLiteral("Folded lines line");
const QString links = QStringLiteral("Links");
const QString list = QStringLiteral("Auto-completion list");
const QString chosenInList = QStringLiteral("Auto-completion chosen line");
const QString box = QStringLiteral("Parameter box");
const QString parameterInBox = QStringLiteral("Parameter box current parameter");
const QString inputMethod = QStringLiteral("Input method text");
const QString compareAdded = QStringLiteral("Compare added line");
const QString compareRemoved = QStringLiteral("Compare removed line");
const QString compareChanged = QStringLiteral("Compare changed line");
const QString compareMoved = QStringLiteral("Compare moved line");
const QString compareWords = QStringLiteral("Compare changed words");
const QString compareSpace = QStringLiteral("Compare empty space");
const std::vector<Part> &all()
{
    static const std::vector<Part> parts{
        {bookmarkSign, QStringLiteral("Bookmark margin"), true},
        {hiddenArrows, bookmarkSign, false},
        {foldedLine, QStringLiteral("Fold margin"), false},
        {links, QStringLiteral("Tab color dark mode 5"), false},  // before the link under the mouse
        {list, QStringLiteral("Non-printing characters custom color"), true},
        {chosenInList, list, true},
        {box, chosenInList, true},
        {parameterInBox, box, false},
        {inputMethod, parameterInBox, false},
        {compareAdded, inputMethod, true},
        {compareRemoved, compareAdded, true},
        {compareChanged, compareRemoved, true},
        {compareWords, compareChanged, true, false},
        {compareMoved, compareWords, true},
        {compareSpace, compareMoved, true},
    };
    return parts;
}

const Part *find(const QString &name)
{
    const auto found = std::find_if(all().begin(), all().end(), [&name](const Part &part) { return part.name == name; });
    return found == all().end() ? nullptr : &*found;
}

std::optional<QColor> ownText(const TextTheme &theme, const QString &name)
{
    const ThemeStyle *style = theme.global(name);
    return style == nullptr ? std::nullopt : style->foreground;
}

std::optional<QColor> ownBackground(const TextTheme &theme, const QString &name)
{
    const ThemeStyle *style = theme.global(name);
    return style == nullptr ? std::nullopt : style->background;
}

QColor text(const TextTheme &theme, const QString &name)
{
    return ownText(theme, name).value_or(textWithout(theme, name));
}

QColor background(const TextTheme &theme, const QString &name)
{
    return ownBackground(theme, name).value_or(backgroundWithout(theme, name));
}

QColor textWithout(const TextTheme &theme, const QString &name)
{
    const ColourTable &colours = coloursOf(nullptr);
    if (isInRoot(name))
        return part_colors::ofRoot(theme, name, part_colors::Text);
    if (name == hiddenArrows)
        return theme.textOf(QStringLiteral("Fold"));
    if (name == list)
        return colours.colour(ColourRole::ListText);
    if (name == chosenInList)
        return colours.colour(ColourRole::SelectionText);
    if (name == box)
        return colours.colour(ColourRole::TooltipText);
    if (name == parameterInBox)
        return text(theme, box);
    if (name == inputMethod)
        return part_colors::ofRoot(theme, name, part_colors::Text);
    return theme.normalText();
}

QColor backgroundWithout(const TextTheme &theme, const QString &name)
{
    const ColourTable &colours = coloursOf(nullptr);
    if (isInRoot(name))
        return part_colors::ofRoot(theme, name, part_colors::Background);
    if (name == list)
        return colours.colour(ColourRole::ListRowBackground);
    if (name == chosenInList)
        return colours.colour(ColourRole::SelectionBackground);
    if (name == box)
        return colours.colour(ColourRole::TooltipBackground);
    return theme.normalBackground();
}

} // namespace own_parts

} // namespace chrono_text
