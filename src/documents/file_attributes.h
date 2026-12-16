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

#include <QString>

class QFileDevice;

// --- Version ------------------------------------------------------------
// file_attributes.h 0.2.75

// --- Version history ----------------------------------------------------
// v0.2.75: Initial release

namespace chrono_text {

// What a file has beside its text. A save writes a new file in the place of the old one, and nothing of this may get lost.
namespace file_attributes {

// Gives `newFile` the owner, the group, the permissions, the access rules (ACLs) and the other extended attributes of the file at `oldPath`, as far
// as the system allows it. What can't be given only takes rights away: nobody gets more than the old file gave. To be done before the text is
// written. False: the permissions are not what they should be. Without an old file, or when both are the same file, nothing happens.
bool take(QFileDevice &newFile, const QString &oldPath);

} // namespace file_attributes

} // namespace chrono_text
