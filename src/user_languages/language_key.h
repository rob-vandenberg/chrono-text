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

// --- Version ------------------------------------------------------------
// language_key.h 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

// The languages of the user have a key among those of the program: in a tab, in a theme and in the sessions.
namespace chrono_text::user_language_key {

inline const QString start = QStringLiteral("user:");
// "User Defined Language" itself: the one without a name, to try things out.
inline const QString &scratch = start;

// In a theme as it is complete: the look of every one that the theme says nothing about.
inline const QString anyOne = QStringLiteral("user");

inline bool isOne(const QString &language) { return language.startsWith(start); }
inline QString of(const QString &name) { return start + name; }
inline QString nameIn(const QString &key) { return key.mid(start.size()); }

} // namespace chrono_text::user_language_key
