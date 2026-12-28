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

#include "compare/tab_homes.h"

#include <algorithm>

// --- Version ------------------------------------------------------------
// tab_homes.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

void TabHomes::remember(Document *document, const DocumentTabs::Lists &lists)
{
    forget(document);
    for (std::size_t area = 0; area < lists.size(); ++area) {
        const std::vector<Document *> &row = lists[area];
        const auto found = std::find(row.begin(), row.end(), document);
        if (found == row.end())
            continue;
        m_homes.push_back({document, area, Row(row.begin(), row.end()), static_cast<std::size_t>(found - row.begin())});
        return;
    }
}

void TabHomes::forget(const Document *document)
{
    std::erase_if(m_homes, [document](const Home &home) { return home.document == nullptr || home.document == document; });
}

DocumentTabs::Lists TabHomes::back(DocumentTabs::Lists now) const
{
    std::vector<const Home *> homes;
    for (const Home &home : m_homes) {
        if (home.document != nullptr)
            homes.push_back(&home);
    }
    for (const Home *home : homes) {
        for (std::vector<Document *> &row : now)
            std::erase(row, home->document);
    }
    // From left to right, so that a tab finds the one before it, also when that came back too.
    std::sort(homes.begin(), homes.end(), [](const Home *one, const Home *other) { return one->place < other->place; });
    for (const Home *home : homes) {
        std::vector<Document *> &row = now.at(home->area);
        const auto placeOf = [&row](const QPointer<Document> &document) { return document == nullptr ? row.end() : std::find(row.begin(), row.end(), document); };
        auto place = row.end();
        bool isFound = false;
        for (std::size_t before = home->place; before > 0 && !isFound; --before) {
            if (const auto there = placeOf(home->row[before - 1]); there != row.end()) {
                place = there + 1;
                isFound = true;
            }
        }
        for (std::size_t after = home->place + 1; after < home->row.size() && !isFound; ++after) {
            place = placeOf(home->row[after]);
            isFound = place != row.end();
        }
        row.insert(place, home->document);
    }
    // The second area was only there for the comparisons: what the user opened in it goes along.
    if (!m_isSplit) {
        for (Document *document : now[1]) {
            if (std::find(now[0].begin(), now[0].end(), document) == now[0].end())
                now[0].push_back(document);
        }
        now[1].clear();
    }
    return now;
}

} // namespace chrono_text
