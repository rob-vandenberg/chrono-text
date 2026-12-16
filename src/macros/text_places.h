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

#include "macro_step.h"

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// text_places.h 0.2.106

// --- Version history ----------------------------------------------------
// v0.2.106: Initial release

namespace chrono_text {

// The carets and selections of a text area as a step of a macro, and back. A place that the text doesn't have becomes the nearest one it has.
namespace text_places {

MacroStep of(ScintillaEditBase *textArea);
void show(ScintillaEditBase *textArea, const MacroStep &step);

} // namespace text_places

} // namespace chrono_text
