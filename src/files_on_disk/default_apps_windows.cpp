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

#include <windows.h>
#include <shlwapi.h>

#include <array>

// --- Version ------------------------------------------------------------
// default_apps_windows.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Initial release: Windows

namespace chrono_text {

namespace default_apps {

QString programFor(const QString &extension)
{
    const std::wstring dotted = (QLatin1Char('.') + extension).toStdWString();
    std::array<wchar_t, 1024> name{};
    auto size = static_cast<DWORD>(name.size());
    // Without the flag, Windows gives the program that asks "Open with".
    if (FAILED(AssocQueryStringW(ASSOCF_INIT_IGNOREUNKNOWN, ASSOCSTR_FRIENDLYAPPNAME, dotted.c_str(), nullptr, name.data(), &size)))
        return {};
    return QString::fromWCharArray(name.data());
}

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
