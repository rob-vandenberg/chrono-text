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

#include "documents/file_attributes.h"

// --- Version ------------------------------------------------------------
// file_attributes_windows.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: A comment
// v1.2.172: Initial release: Windows

namespace chrono_text {

namespace file_attributes {

// The system gives them to the new file when it takes the place of the old one: see ReplacingFile.
bool take(QFileDevice &, const QString &)
{
    return true;
}

} // namespace file_attributes

} // namespace chrono_text
