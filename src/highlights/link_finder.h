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

#include <QByteArray>
#include <QString>

#include <string_view>
#include <vector>

// --- Version ------------------------------------------------------------
// link_finder.h 0.2.71

// --- Version history ----------------------------------------------------
// v0.2.71: Initial release

namespace chrono_text {

// The addresses in a text.
namespace link_finder {

// What an address can start with: the usual ones, and those of the user, with a colon behind each and spaces between.
std::vector<QByteArray> startsWith(const QString &extraTypes);

// From the top down; `text` is UTF-8. Signs behind an address that belong to the sentence are left out.
std::vector<text_search::Range> in(std::string_view text, const std::vector<QByteArray> &starts);

} // namespace link_finder

} // namespace chrono_text
