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

#include "documents/tab_settings.h"

#include <QSettings>
#include <QString>

#include <array>

// --- Version ------------------------------------------------------------
// tab_settings.cpp 0.1.57

// --- Version history ----------------------------------------------------
// v0.1.57: The other set of state icons
// v0.1.54: Initial release

namespace chrono_text {

namespace {

struct Kept {
    const char *key;
    bool TabSettings::*value;
};
constexpr std::array<Kept, 8> all{{{"tabs/bar-on-active", &TabSettings::hasBar},
                                   {"tabs/others-dimmed", &TabSettings::othersAreDimmed},
                                   {"tabs/close-button", &TabSettings::hasCloseButton},
                                   {"tabs/pin-button", &TabSettings::hasPinButton},
                                   {"tabs/buttons-on-others", &TabSettings::othersHaveButtons},
                                   {"tabs/double-click-closes", &TabSettings::doubleClickCloses},
                                   {"tabs/closing-last-leaves", &TabSettings::closingTheLastLeaves},
                                   {"tabs/other-icons", &TabSettings::hasOtherIcons}}};

} // namespace

TabSettings keptTabSettings(const QSettings *settings)
{
    TabSettings tabs;
    if (settings == nullptr)
        return tabs;
    for (const Kept &each : all)
        tabs.*each.value = settings->value(QLatin1String(each.key), tabs.*each.value).toBool();
    return tabs;
}

void keepTabSettings(QSettings &settings, const TabSettings &tabs)
{
    for (const Kept &each : all)
        settings.setValue(QLatin1String(each.key), tabs.*each.value);
}

} // namespace chrono_text
