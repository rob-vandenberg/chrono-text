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

#include "settings_pages/styles_page.h"

#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// styles_page.cpp 0.1.57

// --- Version history ----------------------------------------------------
// v0.1.57: Initial release

namespace chrono_text {

StylesPage::StylesPage()
    : SettingsPage(QT_TRANSLATE_NOOP("Settings", "Styles"), {QStringLiteral("Style Configurator")})
{
    constexpr int smallestFont = 4;
    constexpr int largestFont = 72;
    constexpr int usualFont = 10;
    constexpr int wide = 300;
    const char *points = QT_TRANSLATE_NOOP("Settings", "points");
    QVBoxLayout *style = group(QT_TRANSLATE_NOOP("Settings", "Style"));
    list(style, QT_TRANSLATE_NOOP("Settings", "Language:"), {QT_TRANSLATE_NOOP("Settings", "The whole editor")}, 0);
    list(style, QT_TRANSLATE_NOOP("Settings", "Style:"), {QT_TRANSLATE_NOOP("Settings", "Default")}, 0);
    field(style, QT_TRANSLATE_NOOP("Settings", "Text color:"));
    field(style, QT_TRANSLATE_NOOP("Settings", "Background color:"));
    list(style, QT_TRANSLATE_NOOP("Settings", "Font:"), {"Noto Sans Mono"}, 0);
    number(style, QT_TRANSLATE_NOOP("Settings", "Size:"), points, smallestFont, largestFont, usualFont);
    tick(style, QT_TRANSLATE_NOOP("Settings", "Bold"));
    tick(style, QT_TRANSLATE_NOOP("Settings", "Italic"));
    tick(style, QT_TRANSLATE_NOOP("Settings", "Underline"));
    QVBoxLayout *all = group(QT_TRANSLATE_NOOP("Settings", "One value for all styles"));
    for (const char *part : {QT_TRANSLATE_NOOP("Settings", "Text color"), QT_TRANSLATE_NOOP("Settings", "Background color"), QT_TRANSLATE_NOOP("Settings", "Font"),
                             QT_TRANSLATE_NOOP("Settings", "Size"), QT_TRANSLATE_NOOP("Settings", "Bold"), QT_TRANSLATE_NOOP("Settings", "Italic"),
                             QT_TRANSLATE_NOOP("Settings", "Underline")})
        tick(all, part);
    QVBoxLayout *extra = group(QT_TRANSLATE_NOOP("Settings", "Extra for the language"));
    field(extra, QT_TRANSLATE_NOOP("Settings", "Extensions:"), Place::Normal, wide);
    field(extra, QT_TRANSLATE_NOOP("Settings", "Keywords:"), Place::Normal, wide);
    for (QVBoxLayout *each : {style, all, extra})
        comesLater(each);
}

} // namespace chrono_text
