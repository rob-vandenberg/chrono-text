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

#include "files_on_disk/default_apps_windows.h"

#include <QDesktopServices>
#include <QSettings>
#include <QUrl>

// --- Version ------------------------------------------------------------
// default_apps_windows.cpp 1.3.182

// --- Version history ----------------------------------------------------
// v1.3.182: Only the page of Windows: the program of an extension comes from file_types_windows
// v1.2.174: Initial release: Windows

namespace chrono_text {

namespace default_apps {

void openPage()
{
    const QString program = QStringLiteral("Chrono Text");
    QString address = QStringLiteral("ms-settings:defaultapps");
    const auto knows = [&program](const char *root) {
        return QSettings(QLatin1String(root) + QStringLiteral("\\SOFTWARE\\RegisteredApplications"), QSettings::NativeFormat).contains(program);
    };
    if (knows("HKEY_CURRENT_USER"))
        address += QStringLiteral("?registeredAppUser=Chrono%20Text");
    else if (knows("HKEY_LOCAL_MACHINE"))
        address += QStringLiteral("?registeredAppMachine=Chrono%20Text");
    QDesktopServices::openUrl(QUrl(address));
}

} // namespace default_apps

} // namespace chrono_text
