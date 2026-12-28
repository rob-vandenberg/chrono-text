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

#include <cstddef>
#include <list>

// --- Version ------------------------------------------------------------
// line_moves.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

// Where the lines of a text went since it was changed: runs of lines from before, with what was added between them. However many changes there
// are, one right behind the other costs next to nothing.
class LineMoves
{
public:
    struct Run {
        std::ptrdiff_t first = -1;  // the line from before; -1: added
        std::ptrdiff_t count = 0;
    };

    bool isEmpty() const { return m_runs.empty(); }
    void clear();
    // From a text of so many lines, one at least.
    void start(std::ptrdiff_t lines);
    void insert(std::ptrdiff_t line, std::ptrdiff_t count);
    // The lines from `line` up to `end`.
    void remove(std::ptrdiff_t line, std::ptrdiff_t end);
    // The lines there are now.
    std::ptrdiff_t count() const { return m_count; }
    const std::list<Run> &runs() const { return m_runs; }

private:
    // Goes to the run that starts at this line, and makes it one; the end when the line is behind the last.
    void goTo(std::ptrdiff_t line);

    std::list<Run> m_runs;
    std::list<Run>::iterator m_at;  // the run of the last change
    std::ptrdiff_t m_line = 0;      // where that starts
    std::ptrdiff_t m_count = 0;
};

} // namespace chrono_text
