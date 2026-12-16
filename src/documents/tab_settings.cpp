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

#include <algorithm>
#include <array>

// --- Version ------------------------------------------------------------
// tab_settings.cpp 0.2.84

// --- Version history ----------------------------------------------------
// v0.2.84: The preview at the document map
// v0.2.82: The settings of the tab bar, Ctrl+Tab and the preview
// v0.1.57: The other set of state icons
// v0.1.54: Initial release

namespace chrono_text {

namespace {

struct Kept {
    const char *key;
    bool TabSettings::*value;
};
constexpr std::array<Kept, 18> all{{{"tabs/bar-on-active", &TabSettings::hasBar},
                                   {"tabs/others-dimmed", &TabSettings::othersAreDimmed},
                                   {"tabs/close-button", &TabSettings::hasCloseButton},
                                   {"tabs/pin-button", &TabSettings::hasPinButton},
                                   {"tabs/buttons-on-others", &TabSettings::othersHaveButtons},
                                   {"tabs/double-click-closes", &TabSettings::doubleClickCloses},
                                   {"tabs/closing-last-leaves", &TabSettings::closingTheLastLeaves},
                                   {"tabs/other-icons", &TabSettings::hasOtherIcons},
                                   {"tabs/hidden", &TabSettings::isHidden},
                                   {"tabs/several-rows", &TabSettings::hasRows},
                                   {"tabs/vertical", &TabSettings::isVertical},
                                   {"tabs/small", &TabSettings::isSmall},
                                   {"tabs/locked", &TabSettings::isLocked},
                                   {"tabs/only-pinned-have-pins", &TabSettings::onlyPinnedHavePins},
                                   {"tabs/switch-with-list", &TabSettings::switchesWithList},
                                   {"tabs/switch-to-recent", &TabSettings::switchesToRecent},
                                   {"tabs/previews", &TabSettings::hasPreviews},
                                   {"tabs/previews-at-map", &TabSettings::hasMapPreviews}}};
const QString longestKey = QStringLiteral("tabs/longest-name");

} // namespace

TabSettings keptTabSettings(const QSettings *settings)
{
    TabSettings tabs;
    if (settings == nullptr)
        return tabs;
    for (const Kept &each : all)
        tabs.*each.value = settings->value(QLatin1String(each.key), tabs.*each.value).toBool();
    tabs.longestName = std::clamp(settings->value(longestKey, tabs.longestName).toInt(), 0, TabSettings::longestLimit);
    return tabs;
}

void keepTabSettings(QSettings &settings, const TabSettings &tabs)
{
    for (const Kept &each : all)
        settings.setValue(QLatin1String(each.key), tabs.*each.value);
    settings.setValue(longestKey, tabs.longestName);
}

} // namespace chrono_text
