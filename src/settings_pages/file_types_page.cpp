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

#include "settings_pages/file_types_page.h"

#include "settings/scaled_sizes.h"
#include "settings_pages/language_list.h"

#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// file_types_page.cpp 0.1.57

// --- Version history ----------------------------------------------------
// v0.1.57: Initial release

namespace chrono_text {

FileTypesPage::FileTypesPage()
    : SettingsPage(QT_TRANSLATE_NOOP("Settings", "File types"), {QStringLiteral("File Association")})
{
    constexpr int listWidth = 260;
    QVBoxLayout *types = group(QT_TRANSLATE_NOOP("Settings", "Open with Chrono Text"));
    auto *list = new LanguageList(false, Qt::Unchecked);
    setScaledFixedWidth(list, listWidth);
    types->addWidget(list);
    letGroupGrow(0);
    comesLater(types);
}

} // namespace chrono_text
