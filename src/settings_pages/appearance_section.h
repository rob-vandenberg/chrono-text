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

class CSettingsWindow;
class QSettings;

// --- Version ------------------------------------------------------------
// appearance_section.h 1.2.160

// --- Version history ----------------------------------------------------
// v1.2.160: Files with clear names and places
// v0.2.71: The same word elsewhere, matching tags and links
// v0.0.40: Initial release

namespace chrono_text {

class TextHighlights;
class TextStyler;

// Adds the section Appearance, how the text in the editor looks, with its sub-sections.
void addAppearancePages(CSettingsWindow &window, TextStyler &styler, TextHighlights &highlights, QSettings &settings);

} // namespace chrono_text
