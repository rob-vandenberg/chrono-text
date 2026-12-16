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

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// result_look.h 0.2.72

// --- Version history ----------------------------------------------------
// v0.2.72: Initial release

namespace chrono_text {

struct TextTheme;

// The look of the list of results: the part "Search result" of the theme.
namespace result_look {

// The name of that part, as if it was a language.
inline const QString language = QStringLiteral("searchResult");

void show(ScintillaEditBase *area, const TextTheme &theme);
// The current line alone, for the sample of the Theme Editor.
void showCurrentLine(ScintillaEditBase *area, const TextTheme &theme);
// Gives the text of the sample, with marks around its matches, the styles of a list; returns it without the marks.
QByteArray takeMatches(const QByteArray &sample, QByteArray &styles);

} // namespace result_look

} // namespace chrono_text
