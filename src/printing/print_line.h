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

#include <QtGlobal>

#include <array>

// --- Version ------------------------------------------------------------
// print_line.h 0.2.91

// --- Version history ----------------------------------------------------
// v0.2.91: Initial release

namespace chrono_text {

// The header or the footer of a page.
namespace print_line {

// How wide the text at the left, in the middle and at the right may be, with `gap` between them: as wide as it wants to be, unless it
// would run into another one.
std::array<qreal, 3> roomsOf(const std::array<qreal, 3> &wanted, qreal width, qreal gap);

} // namespace print_line

} // namespace chrono_text
