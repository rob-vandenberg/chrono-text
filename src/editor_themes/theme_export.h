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

#include <QByteArray>

// --- Version ------------------------------------------------------------
// theme_export.h 1.2.160

// --- Version history ----------------------------------------------------
// v1.2.160: Files with clear names and places
// v1.2.155: Writes a whole theme for other programs; the own files of the program are JSON files (theme_json.h)
// v0.2.99: Writes global styles that the file doesn't have yet
// v0.1.58: Initial release

namespace chrono_text {

// A theme as a file for other programs. It has no layers there: every color of every part is in it.
namespace theme_export {

QByteArray text(const LayeredTheme &theme);

} // namespace theme_export

} // namespace chrono_text
