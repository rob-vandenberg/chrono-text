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

#pragma once

#include <QUrl>

#include <functional>

// --- Version ------------------------------------------------------------
// browsers.h 0.2.81

// --- Version history ----------------------------------------------------
// v0.2.81: Initial release

namespace chrono_text {

enum class Browser { Default, Firefox, Chrome };

// The browsers of the computer. The tests put their own in their place.
struct Browsers {
    std::function<bool(Browser)> isInstalled;
    std::function<bool(Browser, const QUrl &)> open;  // false when it can't be started
};

Browsers standardBrowsers();

// The command in a desktop file ("Exec="), with the address where the file wants it.
QStringList browserCommand(const QString &exec, const QUrl &url);

} // namespace chrono_text
