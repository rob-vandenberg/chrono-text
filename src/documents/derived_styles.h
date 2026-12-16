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

#include "documents/text_theme.h"


// --- Version ------------------------------------------------------------
// derived_styles.h 0.1.65

// --- Version history ----------------------------------------------------
// v0.1.65: Initial release

namespace chrono_text {

// The languages that the theme files don't have: a theme gives them the look of the matching parts of the languages it
// does have. They come into the file of a theme only after a change by the user.
namespace derived_styles {

// Gives the theme the languages it doesn't have.
void add(TextTheme &theme);
// After a change of one language in a theme: the derived languages follow the others, and the changed one is the user's own
// from now on, unless it looks as derived again. `start` is the theme as it was opened.
void follow(TextTheme &theme, const TextTheme &start, const QString &changedLanguage);

} // namespace derived_styles

} // namespace chrono_text
