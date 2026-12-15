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

#include "settings_pages/completion_page.h"

#include <QVBoxLayout>


// --- Version ------------------------------------------------------------
// completion_page.cpp 0.1.44

// --- Version history ----------------------------------------------------
// v0.1.44: The name Auto-Completion; matched pairs with an opening and a closing character
// v0.1.43: Initial release

namespace chrono_text {

CompletionPage::CompletionPage()
    : SettingsPage(QT_TRANSLATE_NOOP("Settings", "Auto-Completion"))
{
    constexpr int mostCharacters = 9;
    QVBoxLayout *typing = group(QT_TRANSLATE_NOOP("Settings", "While typing"));
    tick(typing, QT_TRANSLATE_NOOP("Settings", "Suggest words"), true);
    shortChoice(typing, QT_TRANSLATE_NOOP("Settings", "Suggest:"),
                {QT_TRANSLATE_NOOP("Settings", "Functions"), QT_TRANSLATE_NOOP("Settings", "Words"), QT_TRANSLATE_NOOP("Settings", "Both")}, 2,
                Place::Indented);
    number(typing, QT_TRANSLATE_NOOP("Settings", "From character:"), nullptr, 1, mostCharacters, 1, Place::Indented);
    tick(typing, QT_TRANSLATE_NOOP("Settings", "Ignore numbers"), true, Place::Indented);
    tick(typing, QT_TRANSLATE_NOOP("Settings", "Short list"), false, Place::Indented);
    tick(typing, QT_TRANSLATE_NOOP("Settings", "Insert with Tab"), true, Place::Indented);
    tick(typing, QT_TRANSLATE_NOOP("Settings", "Insert with Enter"), true, Place::Indented);
    tick(typing, QT_TRANSLATE_NOOP("Settings", "Show a function's parameters"), true);
    QVBoxLayout *closing = group(QT_TRANSLATE_NOOP("Settings", "Close automatically"));
    for (const char *sign : {"(", "[", "{", "\"", "'"})
        tick(closing, sign);
    tick(closing, QT_TRANSLATE_NOOP("Settings", "html/xml tags"));
    pairs(closing, QT_TRANSLATE_NOOP("Settings", "Open"), QT_TRANSLATE_NOOP("Settings", "Close"),
          {QT_TRANSLATE_NOOP("Settings", "Matched pair 1:"), QT_TRANSLATE_NOOP("Settings", "Matched pair 2:"),
           QT_TRANSLATE_NOOP("Settings", "Matched pair 3:")});
    comesLater(typing);
    comesLater(closing);
}

} // namespace chrono_text
