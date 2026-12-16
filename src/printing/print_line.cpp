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

#include "printing/print_line.h"

#include <algorithm>

// --- Version ------------------------------------------------------------
// print_line.cpp 0.2.91

// --- Version history ----------------------------------------------------
// v0.2.91: Initial release

namespace chrono_text {

namespace print_line {

std::array<qreal, 3> roomsOf(const std::array<qreal, 3> &wanted, qreal width, qreal gap)
{
    const auto [left, middle, right] = wanted;
    if (middle <= 0) {
        if (left <= 0 || right <= 0)
            return {width, 0, width};
        // The shorter one is left whole as long as the other one keeps its half.
        const qreal half = (width - gap) / 2;
        return {std::max(half, width - gap - right), 0, std::max(half, width - gap - left)};
    }
    // The middle one stands in the middle of the page, so both sides have the same room.
    const qreal sides = std::max(left, right);
    if (sides <= 0)
        return {0, width, 0};
    const qreal forMiddle = std::min(middle, std::max((width - 2 * gap) / 3, width - 2 * (sides + gap)));
    const qreal forSides = (width - forMiddle) / 2 - gap;
    return {forSides, forMiddle, forSides};
}

} // namespace print_line

} // namespace chrono_text
