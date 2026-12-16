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

#include <vector>

// --- Version ------------------------------------------------------------
// text_in_view.h 0.2.71

// --- Version history ----------------------------------------------------
// v0.2.71: Initial release

namespace chrono_text {

namespace text_search {

// The parts of the text in view, from the top down: whole lines with their line endings, joined when they follow each
// other. Of a very long line only what can be seen.
std::vector<Range> partsInView(ScintillaEditBase *area);

} // namespace text_search

} // namespace chrono_text
