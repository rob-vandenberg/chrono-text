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

#include "editor_themes/layered_theme.h"
#include "user_languages/user_language.h"

// --- Version ------------------------------------------------------------
// language_looks.h 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

namespace chrono_text::language_looks {

// The look that a theme shows for a language, for its file: every color filled in, and which of them come from a layer below normal text.
UserLanguageLooks shownIn(const TextTheme &theme, const QString &key);
// What a file gives a theme. A background that is that of the normal text of the file is left out, so that no patches show on a theme with another
// paper. `takesColors`: only when both are for the same mode.
LanguageValues valuesOf(const UserLanguageLooks &looks, bool takesColors);

} // namespace chrono_text::language_looks
