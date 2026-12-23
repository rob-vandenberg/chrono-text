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

// --- Version ------------------------------------------------------------
// escape_sequence_lexer.h 1.2.155

// --- Version history ----------------------------------------------------
// v1.2.155: Initial release

namespace Scintilla {
class ILexer5;
}

namespace chrono_text::escape_sequence_lexer {

// The lexer of Lexilla for texts with escape sequences gives a line without any no style: the line keeps the one it had,
// or takes that of the sequence below it, which is hidden. This lexer holds that one: it gives those lines the style of
// normal text, and leaves the lines with sequences to it. It owns the other.
Scintilla::ILexer5 *around(Scintilla::ILexer5 *lexer);

} // namespace chrono_text::escape_sequence_lexer
