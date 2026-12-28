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

#include "compare/local_place.h"

#include <QDir>

// --- Version ------------------------------------------------------------
// local_place.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

namespace {

// Also with backslashes, and as "\\?\UNC\server".
bool isNetwork(const QString &path)
{
    return QDir::fromNativeSeparators(path).startsWith(QStringLiteral("//"));
}

} // namespace

bool local_place::mayFollow(const QString &folder, const QString &other)
{
    // Of Qt a colon in front means its own resources, or a prefix that someone set.
    return !other.startsWith(u':') && (!isNetwork(other) || isNetwork(folder));
}

} // namespace chrono_text
