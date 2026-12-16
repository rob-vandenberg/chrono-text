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

#include <QObject>

#include <cstddef>
#include <vector>

class ScintillaEditBase;

namespace Scintilla {
struct NotificationData;
}

// --- Version ------------------------------------------------------------
// line_marks.h 0.2.75

// --- Version history ----------------------------------------------------
// v0.2.75: Initial release

namespace chrono_text {

// Where the lines of a block went when a command put others in their place.
struct MovedLines {
    struct Source {
        int from = -1;  // the line it was in the old block; -1: a new one
        int last = -1;  // of the old lines that became this one
    };
    std::ptrdiff_t first = 0;  // of the block in the text
    std::ptrdiff_t oldCount = 0;
    std::vector<Source> lines;
    std::vector<int> lost;     // old lines that had a bookmark and are gone
};

// More separate changes than this go into the text as one: each takes the text area some time.
inline constexpr std::size_t mostChanges = 10'000;

// Keeps the bookmarks of a text area with their lines while a command changes a block of lines, and at every Undo and Redo of it.
class LineMarks : public QObject
{
    Q_OBJECT

public:
    static LineMarks *of(ScintillaEditBase *area);

    // Around the change, both within its step for Undo.
    void begin(MovedLines moved);
    void end();

private:
    explicit LineMarks(ScintillaEditBase *area);
    void follow(const Scintilla::NotificationData &change);
    std::vector<int> takeMarks(std::ptrdiff_t first, std::ptrdiff_t count);
    void setMarks(const std::vector<int> &before, MovedLines &moved, bool isBack);

    ScintillaEditBase *m_area;
    std::vector<MovedLines> m_changes;  // each has two numbers in the history of Undo: for its start and its end
    std::vector<int> m_held;            // the marks while the text changes
};

} // namespace chrono_text
