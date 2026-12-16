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
// hidden_lines.h 0.2.83

// --- Version history ----------------------------------------------------
// v0.2.83: The same lines hidden in both areas of tabs
// v0.2.80: Initial release

namespace chrono_text {

// The lines of one text area that View › Hide Lines took away. They stand between two marks on the lines around them, which move along with those lines, and are
// kept as long as the file is open.
class HiddenLines : public QObject
{
    Q_OBJECT

public:
    using Line = std::ptrdiff_t;
    struct Block {
        Line first = 0;
        Line last = 0;
    };
    static constexpr int beginMarker = 18;  // on the line above, and on the line below
    static constexpr int endMarker = 17;

    // The one of this text area, made at the first use; it lives as long as the text area.
    static HiddenLines *of(ScintillaEditBase *area);

    std::vector<Block> blocks() const;
    // The selected lines, or that of the caret; never the first and the last line of the text.
    void hideSelected();
    // Back again: those beside the mark on this line; false when it has none.
    bool showAt(Line line);
    // Back again: those with any of these lines.
    void show(Line first, Line last);
    // Folding and unfolding show lines by themselves.
    void hideAgain();

signals:
    // There are marks now, or no more.
    void changed();

private:
    explicit HiddenLines(ScintillaEditBase *area);
    void mark(const std::vector<Block> &blocks);
    void takeMarks();
    void unhide(const Block &block);

    ScintillaEditBase *m_area;
    bool m_hasAny = false;
    bool m_isMarking = false;
    bool m_waits = false;  // marks that another one changed will be taken
};

} // namespace chrono_text
