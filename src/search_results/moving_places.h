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

#include "search/text_search.h"

#include <cstddef>
#include <vector>

// --- Version ------------------------------------------------------------
// moving_places.h 0.2.72

// --- Version history ----------------------------------------------------
// v0.2.72: Initial release

namespace chrono_text {

// Places in a text that move along when it changes, however many there are: a change only moves the point from where on the
// others are counted differently.
class MovingPlaces
{
public:
    // The start and the end of each place by turns, from the top of the text down; they don't overlap.
    void set(std::vector<text_search::Position> places);
    std::size_t count() const { return m_places.size() / 2; }
    text_search::Range at(std::size_t index) const { return {value(2 * index), value(2 * index + 1)}; }

    void insert(text_search::Position place, text_search::Position length);
    void remove(text_search::Position place, text_search::Position length);

private:
    text_search::Position value(std::size_t index) const { return m_places[index] + (index >= m_from ? m_moved : 0); }
    // The first one at `place` or behind it.
    std::size_t firstFrom(text_search::Position place) const;
    void move(std::size_t from, text_search::Position by);

    std::vector<text_search::Position> m_places;
    std::size_t m_from = 0;  // from this one on
    text_search::Position m_moved = 0;  // so much must be added
};

} // namespace chrono_text
