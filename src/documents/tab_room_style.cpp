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

#include "documents/tab_room_style.h"

#include "documents/document_tab_bar.h"

// --- Version ------------------------------------------------------------
// tab_room_style.cpp 1.3.181

// --- Version history ----------------------------------------------------
// v1.3.181: Initial release

namespace chrono_text {

int TabRoomStyle::pixelMetric(PixelMetric metric, const QStyleOption *option, const QWidget *widget) const
{
    if (metric == PM_TabBarTabHSpace || metric == PM_TabBarTabVSpace) {
        // Both sides together.
        if (const auto *tabs = qobject_cast<const DocumentTabBar *>(widget); tabs != nullptr && tabs->roomAround().has_value())
            return 2 * (metric == PM_TabBarTabHSpace ? tabs->roomAround()->width() : tabs->roomAround()->height());
    }
    return QProxyStyle::pixelMetric(metric, option, widget);
}

} // namespace chrono_text
