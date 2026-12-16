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

#include "macro_runs.h"

#include <utility>
// --- Version ------------------------------------------------------------
// macro_runs.cpp 0.2.107

// --- Version history ----------------------------------------------------
// v0.2.107: Initial release

namespace chrono_text {

bool RunsUntilEnd::goesOn(const Place &now)
{
    const Place before = std::exchange(m_before, now);
    if (now.document != before.document)
        return false;
    if (now.line == before.line && now.lines >= before.lines)
        return false;
    const int direction = now.line > before.line ? 1 : now.line < before.line ? -1 : m_direction;
    const bool turnsRound = m_direction != 0 && direction != m_direction;
    m_direction = direction;
    if (turnsRound)
        return false;
    const std::ptrdiff_t lastLine = now.lines - 1;
    // The run began on the last line that there is in its direction.
    if (direction < 0 ? before.line == 0 : before.line >= before.lines - 1)
        return false;
    // The end of a file that ends with a line ending is no line to work on.
    return direction < 0 || now.line < lastLine || !now.isEmptyLine;
}

} // namespace chrono_text
