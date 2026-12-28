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

#include "compare/compare_settings.h"

#include <QSettings>
#include <QString>

#include <array>
#include <utility>

// --- Version ------------------------------------------------------------
// compare_settings.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

namespace {

template <typename Values, std::size_t size>
Values kept(const QSettings *settings, const std::array<std::pair<const char *, bool Values::*>, size> &keys)
{
    Values values;
    for (const auto &[key, member] : keys) {
        if (settings != nullptr)
            values.*member = settings->value(QLatin1String(key), values.*member).toBool();
    }
    return values;
}

template <typename Values, std::size_t size>
void keep(QSettings &settings, const Values &values, const std::array<std::pair<const char *, bool Values::*>, size> &keys)
{
    for (const auto &[key, member] : keys)
        settings.setValue(QLatin1String(key), values.*member);
}

constexpr std::array<std::pair<const char *, bool CompareSettings::*>, 7> settingKeys{{
    {"compare/first-is-new", &CompareSettings::firstIsNew},
    {"compare/old-last", &CompareSettings::showsOldLast},
    {"compare/next-tab", &CompareSettings::takesNextTab},
    {"compare/warn-encodings", &CompareSettings::warnsAboutEncodings},
    {"compare/wrap-around", &CompareSettings::wrapsAround},
    {"compare/first-again", &CompareSettings::goesToFirstAgain},
    {"compare/compact-bar", &CompareSettings::hasCompactBar},
}};
constexpr std::array<std::pair<const char *, bool CompareTicks::*>, 4> tickKeys{{
    {"compare/ignore-spaces", &CompareTicks::ignoresSpaces},
    {"compare/ignore-empty-lines", &CompareTicks::ignoresEmptyLines},
    {"compare/ignore-case", &CompareTicks::ignoresCase},
    {"compare/detect-moves", &CompareTicks::detectsMoves},
}};
constexpr std::array<std::pair<const char *, bool CompareMenuTicks::*>, 1> barKeys{{{"compare/navigation-bar", &CompareMenuTicks::showsBar}}};

} // namespace

CompareSettings keptCompareSettings(const QSettings *settings)
{
    return kept(settings, settingKeys);
}

void keepCompareSettings(QSettings &settings, const CompareSettings &compare)
{
    keep(settings, compare, settingKeys);
}

CompareMenuTicks keptCompareTicks(const QSettings *settings)
{
    CompareMenuTicks ticks = kept(settings, barKeys);
    ticks.ticks = kept(settings, tickKeys);
    return ticks;
}

void keepCompareTicks(QSettings &settings, const CompareMenuTicks &ticks)
{
    keep(settings, ticks, barKeys);
    keep(settings, ticks.ticks, tickKeys);
}

} // namespace chrono_text
