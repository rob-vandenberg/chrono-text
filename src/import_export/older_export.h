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

// --- Version ------------------------------------------------------------
// older_export.h 2.0.187

// --- Version history ----------------------------------------------------
// v2.0.187: Initial release: the files of Export of older versions, from the settings pages

namespace chrono {
class ExportFile;
}

namespace chrono_text {

// The files of Export of older versions of this program, with everything where it is now: at first the shortcuts and the theme files stood among the
// settings, and the themes had other file names.
namespace older_export {

void update(chrono::ExportFile &file);

} // namespace older_export

} // namespace chrono_text
