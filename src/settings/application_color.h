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

#include <QColor>

// --- Version ------------------------------------------------------------
// application_color.h 1.2.161

// --- Version history ----------------------------------------------------
// v1.2.161: Initial release: the colors that only Chrono Text has, from its own UI theme files

namespace chrono_text {

// A color that only Chrono Text has, by its name in src/ui-themes/, in the theme in use. No color of the interface stands in the code.
QColor applicationColor(const char *name);

} // namespace chrono_text
