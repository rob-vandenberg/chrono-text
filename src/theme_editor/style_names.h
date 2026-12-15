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
// style_names.h 0.1.60

// --- Version history ----------------------------------------------------
// v0.1.60: Initial release

namespace chrono_text {

// The plain names of the parts of a text, for someone who never heard of styles ("Comments", "Text between quotes").
namespace style_names {

// Of a style of a language, by its number; empty for a language without plain names.
QString ofLanguage(const QString &language, int style);
// Of a global style, by its name in the theme file; that name itself when it has no plain one.
QString ofGlobal(const QString &name);

} // namespace style_names

} // namespace chrono_text
