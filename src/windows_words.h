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
// windows_words.h 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Initial release: Windows

namespace chrono_text {

// Windows has its own names for some things: "Recycle Bin" where other desktops have a trash. In the code every text has the general word; on
// Windows these go before it, in every language. Called again after another language was installed.
void useWindowsWords();

} // namespace chrono_text
