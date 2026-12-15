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

#include "settings_pages/large_files_page.h"

#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// large_files_page.cpp 0.1.55

// --- Version history ----------------------------------------------------
// v0.1.55: Initial release

namespace chrono_text {

LargeFilesPage::LargeFilesPage()
    : SettingsPage(QT_TRANSLATE_NOOP("Settings", "Large files"), {QStringLiteral("Performance")})
{
    constexpr int mostMegabytes = 2046;
    constexpr int usualMegabytes = 200;
    QVBoxLayout *limits = group(QT_TRANSLATE_NOOP("Settings", "Limits"));
    tick(limits, QT_TRANSLATE_NOOP("Settings", "Limit what large files do"), true);
    number(limits, QT_TRANSLATE_NOOP("Settings", "From:"), QT_TRANSLATE_NOOP("Settings", "MB"), 1, mostMegabytes, usualMegabytes, Place::Indented);
    tick(limits, QT_TRANSLATE_NOOP("Settings", "Turn word wrap off"), true, Place::Indented);
    QVBoxLayout *on = group(QT_TRANSLATE_NOOP("Settings", "Leave on in large files"));
    tick(on, QT_TRANSLATE_NOOP("Settings", "Matching brackets"));
    tick(on, QT_TRANSLATE_NOOP("Settings", "Completion"));
    tick(on, QT_TRANSLATE_NOOP("Settings", "Highlighting the same word"));
    tick(on, QT_TRANSLATE_NOOP("Settings", "Links"));
    QVBoxLayout *huge = group(QT_TRANSLATE_NOOP("Settings", "Files of 2 GB and more"));
    tick(huge, QT_TRANSLATE_NOOP("Settings", "Open them without a warning"));
    for (QVBoxLayout *each : {limits, on, huge})
        comesLater(each);
}

} // namespace chrono_text
