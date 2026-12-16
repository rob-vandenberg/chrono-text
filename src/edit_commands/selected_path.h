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

#include <QString>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// selected_path.h 0.2.76

// --- Version history ----------------------------------------------------
// v0.2.76: Initial release

namespace chrono_text {

// What is selected, without blanks around it; or what stands around the caret up to the next blank, quote or bracket.
QString typedPath(ScintillaEditBase *area);
// "~" and variables such as $HOME or ${HOME} filled in, and from `folder` when it is no full path.
QString fullPathOf(const QString &typed, const QString &folder);
// What is selected, or the word at the caret, on one line.
QString selectedWords(ScintillaEditBase *area);

} // namespace chrono_text
