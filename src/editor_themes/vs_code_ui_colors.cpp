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

#include "editor_themes/vs_code_ui_colors.h"

#include "chrono/look/contrast.h"
#include "editor_themes/vs_code_colors.h"
#include "editor_themes/vs_code_editor_colors.h"
#include "editor_themes/vs_code_table.h"

#include <algorithm>
#include <functional>
#include <map>

// --- Version ------------------------------------------------------------
// vs_code_ui_colors.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Initial release

namespace chrono_text {

namespace {

using chrono::ColourRole;
using chrono::ColourTable;

constexpr double leastContrast = 3;

bool isWritten(const QString &name)
{
    // A border around everything is for high contrast: no color of this program is one.
    return !name.startsWith(QLatin1Char('=')) && !name.startsWith(QLatin1String("contrast"));
}

} // namespace

namespace vs_code_ui_colors {

bool areIn(const VsCodeTheme &theme)
{
    static const QStringList others{QStringLiteral("charts."), QStringLiteral("terminal."), QStringLiteral("minimap.")};
    return std::any_of(theme.colors.begin(), theme.colors.end(), [](const auto &each) {
        const QString &name = each.first;
        return vs_code_table::defaults().contains(name) && !vs_code_editor_colors::isOfTextArea(name)
               && std::none_of(others.begin(), others.end(), [&name](const QString &other) { return name.startsWith(other); });
    });
}

ColourTable from(const VsCodeTheme &theme)
{
    ColourTable result = theme.isDark() ? ColourTable::dark() : ColourTable::light();
    const VsCodeColors colors(theme);
    const QString backgroundOfText = QStringLiteral("editor.background");
    const QColor last = vs_code_theme::over(colors.color(backgroundOfText).value_or(result.colour(ColourRole::WindowBackground)), result.colour(ColourRole::WindowBackground));
    std::map<ColourRole, QColor> found;
    // The color of a role over what is behind it, which can be another role with an opacity.
    const std::function<QColor(ColourRole)> colorOf = [&](ColourRole role) {
        if (const auto known = found.find(role); known != found.end())
            return known->second;
        const auto &rows = vs_code_table::roleColors();
        const auto row = std::find_if(rows.begin(), rows.end(), [role](const auto &each) { return each.role == role; });
        if (row == rows.end())
            return result.colour(role);
        const QColor behind = row->behind == role ? last : colorOf(row->behind);
        const std::optional<QColor> color = colors.first(row->names);
        return found[role] = color ? vs_code_theme::over(*color, behind) : behind;
    };
    for (const vs_code_table::BaseColor &each : vs_code_table::baseColors()) {
        if (const std::optional<QColor> color = colors.color(each.name))
            result.setBase(each.base, vs_code_theme::over(*color, colorOf(ColourRole::WindowBackground)));
    }
    for (const vs_code_table::RoleColor &each : vs_code_table::roleColors())
        result.setColour(each.role, colorOf(each.role));
    chrono::makeTextsReadable(result, leastContrast);
    return result;
}

void addTo(VsCodeTheme &result, const ColourTable &colors)
{
    for (const vs_code_table::RoleColor &each : vs_code_table::roleColors()) {
        // More roles of this program can have one name: the first of them is written.
        if (const auto name = std::find_if(each.names.begin(), each.names.end(), isWritten); name != each.names.end())
            result.colors.emplace(*name, colors.colour(each.role));
    }
    result.colors.emplace(QStringLiteral("editorInfo.foreground"), colors.base(chrono::BaseColour::Information));
}

} // namespace vs_code_ui_colors

} // namespace chrono_text
