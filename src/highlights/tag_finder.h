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

#include <QDeadlineTimer>

#include <string_view>
#include <vector>

// --- Version ------------------------------------------------------------
// tag_finder.h 0.2.71

// --- Version history ----------------------------------------------------
// v0.2.71: Initial release

namespace chrono_text {

// The tag at a place in an HTML or XML text, and its partner.
namespace tag_finder {

struct Manner {
    bool isXml = false;  // capitals count, and every tag needs an end
    bool looksInZones = false;  // comments, PHP and ASP
};

struct Found {
    std::vector<text_search::Range> tags;  // without their attributes; empty: there is no tag, or it has no partner
    std::vector<text_search::Range> attributes;
};

// Reads from the start of the text, which tells whether a place is in a comment. Nothing is found when the time is over.
Found at(std::string_view text, text_search::Position place, const Manner &manner, const QDeadlineTimer &until);

} // namespace tag_finder

} // namespace chrono_text
