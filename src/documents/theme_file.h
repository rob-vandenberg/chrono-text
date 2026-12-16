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

#include <QByteArray>

#include <optional>

// --- Version ------------------------------------------------------------
// theme_file.h 0.2.99

// --- Version history ----------------------------------------------------
// v0.2.99: Writes global styles that the file doesn't have yet
// v0.1.58: Initial release

namespace chrono_text {

// Changes in the text of a theme file: only the values that differ are replaced, every other byte stays as it was.
namespace theme_file {

// The text with what differs between the two, which have the same styles, put in. `to` can have more global styles, behind the others. Empty when the text has no such style, or
// would not read back as `to`.
std::optional<QByteArray> changed(const QByteArray &text, const TextTheme &from, const TextTheme &to);

} // namespace theme_file

} // namespace chrono_text
