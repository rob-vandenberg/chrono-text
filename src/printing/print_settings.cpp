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

#include "printing/print_settings.h"

#include <QSettings>

#include <algorithm>

// --- Version ------------------------------------------------------------
// print_settings.cpp 0.2.91

// --- Version history ----------------------------------------------------
// v0.2.91: Initial release

namespace chrono_text {

namespace {

constexpr std::array sides{"margin-left", "margin-top", "margin-right", "margin-bottom"};
constexpr std::array places{"left", "middle", "right"};

QString keyOf(const QString &name)
{
    return QStringLiteral("printing/") + name;
}

PrintSettings::Line keptLine(const QSettings &settings, const QString &name)
{
    PrintSettings::Line line;
    const auto value = [&settings, &name](const char *part, const QVariant &usual) { return settings.value(keyOf(name + QLatin1Char('-') + QLatin1String(part)), usual); };
    for (std::size_t place = 0; place < places.size(); ++place)
        line.texts[place] = value(places[place], QString()).toString();
    line.font = value("font", line.font).toString();
    line.size = std::clamp(value("size", line.size).toInt(), PrintSettings::leastSize, PrintSettings::mostSize);
    line.isBold = value("bold", false).toBool();
    line.isItalic = value("italic", false).toBool();
    return line;
}

void keepLine(QSettings &settings, const QString &name, const PrintSettings::Line &line)
{
    const auto keep = [&settings, &name](const char *part, const QVariant &value) { settings.setValue(keyOf(name + QLatin1Char('-') + QLatin1String(part)), value); };
    for (std::size_t place = 0; place < places.size(); ++place)
        keep(places[place], line.texts[place]);
    keep("font", line.font);
    keep("size", line.size);
    keep("bold", line.isBold);
    keep("italic", line.isItalic);
}

} // namespace

PrintSettings keptPrintSettings(const QSettings *settings)
{
    PrintSettings printing;
    if (settings == nullptr)
        return printing;
    printing.hasLineNumbers = settings->value(keyOf(QStringLiteral("line-numbers")), printing.hasLineNumbers).toBool();
    printing.formFeedStartsPage = settings->value(keyOf(QStringLiteral("form-feed")), printing.formFeedStartsPage).toBool();
    constexpr int lastColors = 3;
    printing.colors = static_cast<PrintSettings::Colors>(std::clamp(settings->value(keyOf(QStringLiteral("colors")), static_cast<int>(printing.colors)).toInt(), 0, lastColors));
    for (std::size_t side = 0; side < sides.size(); ++side)
        printing.margins[side] = std::clamp(settings->value(keyOf(QLatin1String(sides[side])), 0).toInt(), 0, PrintSettings::mostMargin);
    printing.header = keptLine(*settings, QStringLiteral("header"));
    printing.footer = keptLine(*settings, QStringLiteral("footer"));
    return printing;
}

void keepPrintSettings(QSettings &settings, const PrintSettings &printing)
{
    settings.setValue(keyOf(QStringLiteral("line-numbers")), printing.hasLineNumbers);
    settings.setValue(keyOf(QStringLiteral("form-feed")), printing.formFeedStartsPage);
    settings.setValue(keyOf(QStringLiteral("colors")), static_cast<int>(printing.colors));
    for (std::size_t side = 0; side < sides.size(); ++side)
        settings.setValue(keyOf(QLatin1String(sides[side])), printing.margins[side]);
    keepLine(settings, QStringLiteral("header"), printing.header);
    keepLine(settings, QStringLiteral("footer"), printing.footer);
}

} // namespace chrono_text
