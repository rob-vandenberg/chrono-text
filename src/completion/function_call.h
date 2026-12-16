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

#include "completion/known_words.h"

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// function_call.h 0.2.79

// --- Version history ----------------------------------------------------
// v0.2.79: Initial release

namespace chrono_text {

// The call of a known function in which the caret stands.
struct FunctionCall {
    const KnownWord *function = nullptr;  // null: none
    std::ptrdiff_t place = 0;             // of its "("
    int parameter = 0;                    // in which the caret stands, from 0
};

FunctionCall callAt(ScintillaEditBase *area, const KnownWords &words);
// Whether this place belongs to a comment or a text between quotes, as far as the language shows these.
bool isCommentOrText(ScintillaEditBase *area, std::ptrdiff_t place);

} // namespace chrono_text
