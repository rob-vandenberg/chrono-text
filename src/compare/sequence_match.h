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

#include <atomic>
#include <vector>

// --- Version ------------------------------------------------------------
// sequence_match.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

// The longest row of numbers that two rows have in common, in the same order.
namespace sequence_match {

// For every place of `first` the place in `second` it goes with, or -1. When the rows differ too much to find the longest in a few seconds, a row that
// is good but not the longest. Stops early when `isCancelled` becomes true.
std::vector<int> find(const std::vector<int> &first, const std::vector<int> &second, const std::atomic<bool> &isCancelled);

} // namespace sequence_match

} // namespace chrono_text
