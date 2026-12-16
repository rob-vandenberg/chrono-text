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

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// blank_operations.h 0.2.75

// --- Version history ----------------------------------------------------
// v0.2.75: Initial release

namespace chrono_text {

// Edit › Blank Operations and Edit › Indent. Blanks are spaces and tabs.
namespace blank_operations {

struct Part {
    qsizetype start = 0;
    qsizetype end = 0;
};
Part withoutBlanks(const QByteArray &text, bool isLeading, bool isTrailing);

void trim(ScintillaEditBase *area, bool isLeading, bool isTrailing);
void tabsToSpaces(ScintillaEditBase *area);
void spacesToTabs(ScintillaEditBase *area, bool isOnlyLeading);
// The line of the caret or the selected lines, one indent.
void indent(ScintillaEditBase *area, bool isMore);

} // namespace blank_operations

} // namespace chrono_text
