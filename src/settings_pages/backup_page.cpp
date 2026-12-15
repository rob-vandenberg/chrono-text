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

#include "settings_pages/backup_page.h"

#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// backup_page.cpp 0.1.55

// --- Version history ----------------------------------------------------
// v0.1.55: Initial release

namespace chrono_text {

BackupPage::BackupPage()
    : SettingsPage(QT_TRANSLATE_NOOP("Settings", "Backup"), {QStringLiteral("Backup")})
{
    QVBoxLayout *old = group(QT_TRANSLATE_NOOP("Settings", "When saving, keep the old file"));
    choice(old, {QT_TRANSLATE_NOOP("Settings", "No"), QT_TRANSLATE_NOOP("Settings", "Simple"), QT_TRANSLATE_NOOP("Settings", "With date")}, 0);
    tick(old, QT_TRANSLATE_NOOP("Settings", "In a folder of its own"));
    field(old, QT_TRANSLATE_NOOP("Settings", "Folder:"), Place::Indented);
    comesLater(old);
}

} // namespace chrono_text
