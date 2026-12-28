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

#include "compare/line_moves.h"

#include <algorithm>

// --- Version ------------------------------------------------------------
// line_moves.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

void LineMoves::clear()
{
    m_runs.clear();
    m_count = 0;
}

void LineMoves::start(std::ptrdiff_t lines)
{
    m_runs.assign(1, {0, lines});
    m_at = m_runs.begin();
    m_line = 0;
    m_count = lines;
}

void LineMoves::insert(std::ptrdiff_t line, std::ptrdiff_t count)
{
    goTo(std::min(line, m_count));
    m_at = m_runs.insert(m_at, {-1, count});
    m_count += count;
}

void LineMoves::remove(std::ptrdiff_t line, std::ptrdiff_t end)
{
    end = std::min(end, m_count);
    if (line >= end)
        return;
    goTo(end);
    goTo(line);
    for (std::ptrdiff_t left = end - line; left > 0;) {
        left -= m_at->count;
        m_at = m_runs.erase(m_at);
    }
    m_count -= end - line;
}

void LineMoves::goTo(std::ptrdiff_t line)
{
    while (m_line > line) {
        --m_at;
        m_line -= m_at->count;
    }
    while (m_at != m_runs.end() && m_line + m_at->count <= line) {
        m_line += m_at->count;
        ++m_at;
    }
    if (m_line == line)
        return;
    // The line is inside this run.
    const std::ptrdiff_t before = line - m_line;
    m_runs.insert(m_at, {m_at->first, before});
    if (m_at->first >= 0)
        m_at->first += before;
    m_at->count -= before;
    m_line = line;
}

} // namespace chrono_text
