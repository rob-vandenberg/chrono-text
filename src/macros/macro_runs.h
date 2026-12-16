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
// --- Version ------------------------------------------------------------
// macro_runs.h 0.2.107

// --- Version history ----------------------------------------------------
// v0.2.107: Initial release

namespace chrono_text {

// How often a macro runs, one time after the other.
struct MacroRuns {
    int times = 1;
    bool isUntilEnd = false;  // until the end of the file, however many times that is
};

// Decides after each run "until the end of file" whether there is another one.
class RunsUntilEnd
{
public:
    // Where the caret is, and in which file.
    struct Place {
        const void *document = nullptr;
        std::ptrdiff_t line = 0;
        std::ptrdiff_t lines = 1;
        bool isEmptyLine = false;
    };
    explicit RunsUntilEnd(const Place &start) : m_before(start) {}

    bool goesOn(const Place &now);

private:
    Place m_before;       // the last run
    int m_direction = 0;  // 1 down, -1 up; 0: not known yet
};

} // namespace chrono_text
