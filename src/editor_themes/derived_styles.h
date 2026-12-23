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

#include "editor_themes/text_theme.h"


// --- Version ------------------------------------------------------------
// derived_styles.h 1.2.160

// --- Version history ----------------------------------------------------
// v1.2.160: Files with clear names and places
// v1.2.155: These languages no longer follow a change of another language: the layers do that
// v1.2.154: The fonts of these languages, for a theme with layers
// v0.1.65: Initial release

namespace chrono_text {

// The languages that the theme files don't have: a theme gives them the look of the matching parts of the languages it
// does have. They come into the file of a theme only after a change by the user.
namespace derived_styles {

// Gives the theme the languages it doesn't have.
void add(TextTheme &theme);
// Whether it is one of these languages.
bool has(const QString &language);
// Gives their styles the font, the size, bold and italic of the matching parts, where they have none of their own.
void giveFonts(TextTheme &theme);

} // namespace derived_styles

} // namespace chrono_text
