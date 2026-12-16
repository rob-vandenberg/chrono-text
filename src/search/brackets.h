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

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// brackets.h 0.2.69

// --- Version history ----------------------------------------------------
// v0.2.69: Initial release

namespace chrono_text {

// The bracket at the caret, ( [ { or its partner: the one before the caret, else the one behind it. Brackets belong
// together when they have the same colour: one in a comment isn't the partner of one in the code.
namespace brackets {

// Puts the caret behind the partner, so that the same command goes back. Without a partner nothing happens.
void goToPartner(ScintillaEditBase *area);
// Selects from one to the other, with both.
void selectBetween(ScintillaEditBase *area);

} // namespace brackets

} // namespace chrono_text
