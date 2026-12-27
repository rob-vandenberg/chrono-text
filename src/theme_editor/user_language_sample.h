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
// user_language_sample.h 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

namespace chrono_text {

struct UserLanguage;

// The sample text of a language of the user in the Theme Editor: a line for each kind of text that the language has, made from its own words.
namespace user_language_sample {

// With the marks of the sample files: around the selected word, and at the caret.
QByteArray textOf(const UserLanguage &language);

} // namespace user_language_sample

} // namespace chrono_text
