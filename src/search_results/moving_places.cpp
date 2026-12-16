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

#include "search_results/moving_places.h"

// --- Version ------------------------------------------------------------
// moving_places.cpp 0.2.72

// --- Version history ----------------------------------------------------
// v0.2.72: Initial release

namespace chrono_text {

using text_search::Position;

void MovingPlaces::set(std::vector<Position> places)
{
    m_places = std::move(places);
    m_from = 0;
    m_moved = 0;
}

std::size_t MovingPlaces::firstFrom(Position place) const
{
    std::size_t low = 0;
    std::size_t high = m_places.size();
    while (low < high) {
        const std::size_t middle = low + (high - low) / 2;
        if (value(middle) < place)
            low = middle + 1;
        else
            high = middle;
    }
    return low;
}

void MovingPlaces::move(std::size_t from, Position by)
{
    if (from >= m_places.size())
        return;
    for (; m_from < from; ++m_from)
        m_places[m_from] += m_moved;
    for (; m_from > from; --m_from)
        m_places[m_from - 1] -= m_moved;
    m_moved += by;
}

void MovingPlaces::insert(Position place, Position length)
{
    std::size_t from = firstFrom(place);
    if (from < m_places.size() && value(from) == place) {
        // Directly behind a match doesn't belong to it, and before one moves it. Where the text of a match was taken out, what
        // comes in is its new text.
        const bool isEnd = from % 2 == 1;
        const bool isEmptied = !isEnd && value(from + 1) == place;
        if (isEnd || isEmptied)
            ++from;
    }
    move(from, length);
}

void MovingPlaces::remove(Position place, Position length)
{
    const std::size_t inside = firstFrom(place + 1);
    const std::size_t behind = firstFrom(place + length);
    for (std::size_t index = inside; index < behind; ++index)
        m_places[index] = place - (index >= m_from ? m_moved : 0);
    move(behind, -length);
}

} // namespace chrono_text
