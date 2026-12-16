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

#include "menu_table.h"

#include <cstddef>
#include <optional>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// edit_commands.h 0.2.75

// --- Version history ----------------------------------------------------
// v0.2.75: Initial release

namespace chrono_text {

// Runs a command of Edit › Indent, Convert Case, Line Operations or Blank Operations; another command does nothing. Gives the number of the line that
// kept a sort from being done, because it has no number.
std::optional<std::ptrdiff_t> runEditCommand(ScintillaEditBase *area, Command command);

} // namespace chrono_text
