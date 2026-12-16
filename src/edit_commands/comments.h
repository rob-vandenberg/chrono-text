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

#include "documents/languages.h"

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// comments.h 0.2.76

// --- Version history ----------------------------------------------------
// v0.2.76: Initial release

namespace chrono_text {

// Edit › Comment/Uncomment, with the signs of a language. Without any sign nothing happens.
namespace comments {

enum class Change { Toggle, Add, Remove };

// Each selected line by itself, or the line of the caret.
void changeLines(ScintillaEditBase *area, const QString &language, Change change);
// The signs around the selection, or around the text of the line of the caret.
void addBlock(ScintillaEditBase *area, const QString &language);
// The innermost pair around the caret or the selection goes.
void removeBlock(ScintillaEditBase *area, const QString &language);

} // namespace comments

} // namespace chrono_text
