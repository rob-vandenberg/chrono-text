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

#include <QByteArrayView>

#include <array>
#include <atomic>
#include <cstdint>
#include <optional>
#include <vector>

// --- Version ------------------------------------------------------------
// compared_lines.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

// What counts as nothing, and whether moved lines are looked for: the ticks of View › Compare.
struct CompareTicks {
    bool ignoresSpaces = false;
    bool ignoresEmptyLines = false;
    bool ignoresCase = false;
    bool detectsMoves = true;
    bool operator==(const CompareTicks &) const = default;
};

// What a line is: the same in both texts, empty and ignored, only in this text (removed or added), partly the same, or the same at another place.
enum class LineKind : std::uint8_t { Equal, Ignored, Alone, Changed, Moved };

// A part of a line, in bytes from its start.
struct LitPart {
    int start = 0;
    int length = 0;
    bool operator==(const LitPart &) const = default;
};

struct ComparedLine {
    LineKind kind = LineKind::Alone;
    // The line in the other text, -1 for none. Equal and changed lines stand level with it, a moved line doesn't.
    std::ptrdiff_t partner = -1;
    std::vector<LitPart> lit;  // of a changed line: the words that differ

    bool isLevel() const { return partner >= 0 && kind != LineKind::Moved; }
};

// The lines of the old and of the new text.
using ComparedLines = std::array<std::vector<ComparedLine>, 2>;

// Watched and stopped from another thread.
struct CompareProgress {
    std::atomic<bool> isCancelled = false;
    std::atomic<int> percent = 0;
};

// Compares two UTF-8 texts line by line, without their line ends. Nothing when it was cancelled.
std::optional<ComparedLines> compareTexts(const std::array<QByteArrayView, 2> &texts, const CompareTicks &ticks, CompareProgress &progress);

// Without the marks of the lines: whether nothing differs.
bool isSame(const ComparedLines &lines);

} // namespace chrono_text
