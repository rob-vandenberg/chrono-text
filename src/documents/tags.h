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

#include <QByteArray>

#include <optional>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// tags.h 0.2.77

// --- Version history ----------------------------------------------------
// v0.2.77: Initial release

namespace chrono_text {

// The tags of HTML and XML in a text area. They look back over a part of the text only, so a large file stays fast.
namespace tags {

// Where the start tag begins that ends right before this place; not one that has no end tag, such as <br> and <img ... />.
std::optional<qsizetype> startTagBefore(ScintillaEditBase *area, qsizetype place);
// Where the start tag begins that belongs to an end tag with this name at `place`.
std::optional<qsizetype> startOfPair(ScintillaEditBase *area, const QByteArray &name, qsizetype place);

} // namespace tags

} // namespace chrono_text
