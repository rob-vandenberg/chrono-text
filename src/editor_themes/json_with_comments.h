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

#include <QByteArray>

// --- Version ------------------------------------------------------------
// json_with_comments.h 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Initial release, from keybindings_file.cpp

namespace chrono_text {

// Plain JSON of a text with // and /* */ comments, and with a comma that has nothing behind it. Empty when a comment has no end.
QByteArray plainJson(const QByteArray &bytes);

} // namespace chrono_text
