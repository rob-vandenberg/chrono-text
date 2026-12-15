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

#include "settings_pages/highlighting_page.h"

#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// highlighting_page.cpp 0.0.40

// --- Version history ----------------------------------------------------
// v0.0.40: Initial release

namespace chrono_text {

HighlightingPage::HighlightingPage()
    : SettingsPage(QT_TRANSLATE_NOOP("Settings", "Highlighting"), {QStringLiteral("Cloud & Link")})
{
    QVBoxLayout *word = group(QT_TRANSLATE_NOOP("Settings", "The same word elsewhere"));
    tick(word, QT_TRANSLATE_NOOP("Settings", "Highlight it"), true);
    tick(word, QT_TRANSLATE_NOOP("Settings", "Match case"), false, Place::Indented);
    tick(word, QT_TRANSLATE_NOOP("Settings", "Whole word only"), true, Place::Indented);
    tick(word, QT_TRANSLATE_NOOP("Settings", "Use the settings of Find"), false, Place::Indented);
    tick(word, QT_TRANSLATE_NOOP("Settings", "In the other view too"), false, Place::Indented);
    QVBoxLayout *all = group(QT_TRANSLATE_NOOP("Settings", "Style all occurrences"));
    tick(all, QT_TRANSLATE_NOOP("Settings", "Match case"));
    tick(all, QT_TRANSLATE_NOOP("Settings", "Whole word only"), true);
    QVBoxLayout *tags = group(QT_TRANSLATE_NOOP("Settings", "Matching tags"));
    tick(tags, QT_TRANSLATE_NOOP("Settings", "Highlight them"), true);
    tick(tags, QT_TRANSLATE_NOOP("Settings", "Highlight their attributes"), true, Place::Indented);
    tick(tags, QT_TRANSLATE_NOOP("Settings", "Highlight comment/php/asp zones"), false, Place::Indented);
    QVBoxLayout *links = group(QT_TRANSLATE_NOOP("Settings", "Links"));
    tick(links, QT_TRANSLATE_NOOP("Settings", "Clickable"), true);
    tick(links, QT_TRANSLATE_NOOP("Settings", "Underline them"), true, Place::Indented);
    tick(links, QT_TRANSLATE_NOOP("Settings", "Draw a box around them"), false, Place::Indented);
    field(links, QT_TRANSLATE_NOOP("Settings", "Extra link types:"), Place::Indented);
    for (QVBoxLayout *each : {word, all, tags, links})
        comesLater(each);
}

} // namespace chrono_text
