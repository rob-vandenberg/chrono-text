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

#include "settings_pages/printing_page.h"

#include <QComboBox>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// printing_page.cpp 0.1.56

// --- Version history ----------------------------------------------------
// v0.1.56: Initial release

namespace chrono_text {

PrintingPage::PrintingPage()
    : SettingsPage(QT_TRANSLATE_NOOP("Settings", "Printing"), {QStringLiteral("Print")})
{
    constexpr int widestMargin = 999;
    QVBoxLayout *pages = group(QT_TRANSLATE_NOOP("Settings", "Pages"));
    tick(pages, QT_TRANSLATE_NOOP("Settings", "Print line numbers"), true);
    tick(pages, QT_TRANSLATE_NOOP("Settings", "A form feed starts a new page"));
    QVBoxLayout *colors = group(QT_TRANSLATE_NOOP("Settings", "Colors"));
    choice(colors, {QT_TRANSLATE_NOOP("Settings", "As on screen"), QT_TRANSLATE_NOOP("Settings", "Inverted"), QT_TRANSLATE_NOOP("Settings", "Black on white"),
                    QT_TRANSLATE_NOOP("Settings", "No background color")}, 3);
    QVBoxLayout *margins = group(QT_TRANSLATE_NOOP("Settings", "Margins"));
    for (const char *side : {QT_TRANSLATE_NOOP("Settings", "Left:"), QT_TRANSLATE_NOOP("Settings", "Top:"), QT_TRANSLATE_NOOP("Settings", "Right:"),
                             QT_TRANSLATE_NOOP("Settings", "Bottom:")})
        number(margins, side, QT_TRANSLATE_NOOP("Settings", "mm"), 0, widestMargin, 0);
    for (QVBoxLayout *each : {pages, colors, margins})
        comesLater(each);
    addLine(QT_TRANSLATE_NOOP("Settings", "Header"));
    addLine(QT_TRANSLATE_NOOP("Settings", "Footer"));
    QVBoxLayout *variables = group(QT_TRANSLATE_NOOP("Settings", "Variables for the header and the footer"));
    QComboBox *variable = list(variables, QT_TRANSLATE_NOOP("Settings", "Variable:"),
                               {QT_TRANSLATE_NOOP("Settings", "Full file name path"), QT_TRANSLATE_NOOP("Settings", "File name"),
                                QT_TRANSLATE_NOOP("Settings", "File directory"), QT_TRANSLATE_NOOP("Settings", "Page"),
                                QT_TRANSLATE_NOOP("Settings", "Short date format"), QT_TRANSLATE_NOOP("Settings", "Long date format"),
                                QT_TRANSLATE_NOOP("Settings", "Time")}, 0);
    buttonBehind(variable, QT_TRANSLATE_NOOP("Settings", "Insert"));
    comesLater(variables);
}

void PrintingPage::addLine(const char *heading)
{
    constexpr int smallestFont = 4;
    constexpr int largestFont = 72;
    constexpr int usualFont = 9;
    QVBoxLayout *line = group(heading);
    for (const char *part : {QT_TRANSLATE_NOOP("Settings", "Left:"), QT_TRANSLATE_NOOP("Settings", "Middle:"), QT_TRANSLATE_NOOP("Settings", "Right:")})
        field(line, part);
    list(line, QT_TRANSLATE_NOOP("Settings", "Font:"), {"Noto Sans Mono"}, 0);
    number(line, QT_TRANSLATE_NOOP("Settings", "Size:"), QT_TRANSLATE_NOOP("Settings", "points"), smallestFont, largestFont, usualFont);
    tick(line, QT_TRANSLATE_NOOP("Settings", "Bold"));
    tick(line, QT_TRANSLATE_NOOP("Settings", "Italic"));
    comesLater(line);
}

} // namespace chrono_text
