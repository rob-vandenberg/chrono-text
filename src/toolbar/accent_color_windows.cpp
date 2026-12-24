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

#include "toolbar/accent_color.h"

#include <QCoreApplication>
#include <QSettings>

#include <windows.h>
#include <dwmapi.h>

#include <utility>

// --- Version ------------------------------------------------------------
// accent_color_windows.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Initial release: Windows

namespace chrono_text {

namespace {

// As chosen in the Settings of Windows, under Personalization, Colors.
QColor accentNow()
{
    const QSettings look(QStringLiteral("HKEY_CURRENT_USER\\SOFTWARE\\Microsoft\\Windows\\DWM"), QSettings::NativeFormat);
    const QVariant kept = look.value(QStringLiteral("AccentColor"));
    if (!kept.isValid())
        return {};
    const auto value = static_cast<COLORREF>(kept.toLongLong());  // blue, green, red
    return {GetRValue(value), GetGValue(value), GetBValue(value)};
}

} // namespace

AccentColor::AccentColor(QObject *parent)
    : QObject(parent)
    , m_color(accentNow())
{
    QCoreApplication::instance()->installNativeEventFilter(this);
}

// Windows tells every window about it.
bool AccentColor::nativeEventFilter(const QByteArray &kind, void *message, qintptr *)
{
    if (kind != "windows_generic_MSG" && kind != "windows_dispatcher_MSG")
        return false;
    const UINT told = static_cast<const MSG *>(message)->message;
    if (told != WM_DWMCOLORIZATIONCOLORCHANGED && told != WM_SETTINGCHANGE)
        return false;
    const QColor color = accentNow();
    if (std::exchange(m_color, color) != color)
        emit changed();
    return false;
}

} // namespace chrono_text
