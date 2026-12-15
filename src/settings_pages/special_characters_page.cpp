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

#include "settings_pages/special_characters_page.h"

#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// special_characters_page.cpp 0.0.40

// --- Version history ----------------------------------------------------
// v0.0.40: Initial release

namespace chrono_text {

SpecialCharactersPage::SpecialCharactersPage()
    : SettingsPage(QT_TRANSLATE_NOOP("Settings", "Special characters"), {QStringLiteral("Editing 2")})
{
    QVBoxLayout *endings = group(QT_TRANSLATE_NOOP("Settings", "Line endings"));
    choice(endings, {QT_TRANSLATE_NOOP("Settings", "As a symbol"), QT_TRANSLATE_NOOP("Settings", "As plain text")}, 0);
    tick(endings, QT_TRANSLATE_NOOP("Settings", "Own color"));
    QVBoxLayout *others = group(QT_TRANSLATE_NOOP("Settings", "Non-printing characters"));
    choice(others, {QT_TRANSLATE_NOOP("Settings", "Abbreviation"), QT_TRANSLATE_NOOP("Settings", "Code point")}, 0);
    tick(others, QT_TRANSLATE_NOOP("Settings", "Own color"));
    tick(others, QT_TRANSLATE_NOOP("Settings", "The same for control characters and Unicode line ends"));
    comesLater(endings);
    comesLater(others);
}

} // namespace chrono_text
