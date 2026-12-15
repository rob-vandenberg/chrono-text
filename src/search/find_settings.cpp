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

#include "search/find_settings.h"

#include <QSettings>

// --- Version ------------------------------------------------------------
// find_settings.cpp 0.1.45

// --- Version history ----------------------------------------------------
// v0.1.45: Initial release

namespace chrono_text {

namespace {

const QString selectionKey = QStringLiteral("search/start-with-selection");
const QString wordKey = QStringLiteral("search/start-with-word");
const QString longestKey = QStringLiteral("search/longest-start");
const QString searchInKey = QStringLiteral("search/selection-to-search-in");
const QString monospacedKey = QStringLiteral("search/monospaced");
const QString matchesKey = QStringLiteral("search/show-all-matches");

} // namespace

FindSettings keptFindSettings(const QSettings *settings)
{
    FindSettings find;
    if (settings == nullptr)
        return find;
    const auto take = [settings](const QString &key, bool &value) { value = settings->value(key, value).toBool(); };
    const auto takeNumber = [settings](const QString &key, int &value) {
        const int kept = settings->value(key, value).toInt();
        if (kept >= FindSettings::fewestCharacters && kept <= FindSettings::mostCharacters)
            value = kept;
    };
    take(selectionKey, find.startsWithSelection);
    take(wordKey, find.startsWithWord);
    takeNumber(longestKey, find.longestStart);
    takeNumber(searchInKey, find.selectionToSearchIn);
    take(monospacedKey, find.isMonospaced);
    take(matchesKey, find.showsAllMatches);
    return find;
}

void keepFindSettings(QSettings &settings, const FindSettings &find)
{
    settings.setValue(selectionKey, find.startsWithSelection);
    settings.setValue(wordKey, find.startsWithWord);
    settings.setValue(longestKey, find.longestStart);
    settings.setValue(searchInKey, find.selectionToSearchIn);
    settings.setValue(monospacedKey, find.isMonospaced);
    settings.setValue(matchesKey, find.showsAllMatches);
}

} // namespace chrono_text
