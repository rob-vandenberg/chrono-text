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

#include "user_languages/language_rules.h"

#include <memory>

// --- Version ------------------------------------------------------------
// user_language_lexer.h 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

namespace Scintilla {
class ILexer5;
}

namespace chrono_text::user_language_lexer {

// Colors and folds the texts in a language of the user. After a change it starts at the nearest line that nothing behind it had a say in.
Scintilla::ILexer5 *make(std::shared_ptr<const LanguageRules> rules);

} // namespace chrono_text::user_language_lexer
