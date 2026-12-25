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

#include "tabs/tab_look.h"

#include "editor_themes/part_colors.h"
#include "editor_themes/text_theme.h"

#include <algorithm>
#include <cmath>

// --- Version ------------------------------------------------------------
// tab_look.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: High contrast, and Custom with the UI colors of an imported VS Code theme
// v1.2.160: Files with clear names and places
// v0.2.101: No color when the theme has it switched off
// v0.2.82: Initial release

namespace chrono_text {

namespace tab_look {

namespace {

double brightness(const QColor &color)
{
    const auto part = [](double value) {
        constexpr double low = 0.04045;
        return value <= low ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * part(color.redF()) + 0.7152 * part(color.greenF()) + 0.0722 * part(color.blueF());
}

const TextTheme &defaultTheme()
{
    static const TextTheme theme = text_themes::read(text_themes::shippedFile(text_themes::lightDefault)).value_or(TextTheme());
    return theme;
}

} // namespace

double contrast(const QColor &one, const QColor &other)
{
    constexpr double flare = 0.05;
    const double first = brightness(one) + flare;
    const double second = brightness(other) + flare;
    return std::max(first, second) / std::min(first, second);
}

QColor mixed(const QColor &one, const QColor &other, double share)
{
    const auto mix = [share](int from, int to) { return static_cast<int>(std::lround(from + (to - from) * share)); };
    return {mix(one.red(), other.red()), mix(one.green(), other.green()), mix(one.blue(), other.blue())};
}

std::array<QColor, colors> colorsOf(const TextTheme &theme, bool isDark, const QColor &text, const QColor &base, double leastContrast)
{
    std::array<QColor, colors> all;
    for (int number = 1; number <= colors; ++number) {
        const QString name = (isDark ? QStringLiteral("Tab color dark mode %1") : QStringLiteral("Tab color %1")).arg(number);
        if (part_colors::isOff(theme, name, part_colors::Background))
            continue;  // the tab looks as one without a color
        QColor color;
        for (const TextTheme *from : {&theme, &defaultTheme()}) {
            const ThemeStyle *style = from->global(name);
            if (!color.isValid() && style != nullptr && style->background.has_value())
                color = QColor(*style->background);
        }
        constexpr int steps = 20;
        QColor shown = color;
        for (int step = 1; step <= steps && contrast(shown, text) < leastContrast; ++step)
            shown = mixed(color, base, static_cast<double>(step) / steps);
        all[static_cast<std::size_t>(number - 1)] = shown;
    }
    return all;
}

QString shortened(const QString &name, int longest)
{
    if (longest <= 0 || name.size() <= longest)
        return name;
    const QString dots = QStringLiteral("...");
    if (longest <= dots.size())
        return name.first(name.at(longest - 1).isHighSurrogate() ? longest + 1 : longest);  // no room for the dots
    const qsizetype room = longest - dots.size();
    const qsizetype point = name.lastIndexOf(QLatin1Char('.'));
    const qsizetype extension = point > 0 ? name.size() - point : 0;
    qsizetype end = extension > 0 && extension < room ? extension : 0;
    qsizetype start = room - end;
    // Never half of a character.
    if (name.at(start - 1).isHighSurrogate())
        --start;
    if (end > 0 && name.at(name.size() - end).isLowSurrogate())
        --end;
    return name.first(start) + dots + name.last(end);
}

} // namespace tab_look

} // namespace chrono_text
