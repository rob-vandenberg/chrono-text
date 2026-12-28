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

#include "compare/block_places.h"

#include <algorithm>

// --- Version ------------------------------------------------------------
// block_places.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

namespace {

constexpr int furthest = 1000;  // lines

struct Block {
    int first;
    int end;  // the line behind it
};

class Chooser
{
public:
    Chooser(const std::vector<block_places::Line> &lines, std::vector<int> &partners, std::vector<int> &others)
        : m_lines(lines)
        , m_partners(partners)
        , m_others(others)
    {
    }

    void run()
    {
        const int count = static_cast<int>(m_lines.size());
        for (int line = 0; line < count;) {
            if (partner(line) >= 0) {
                ++line;
                continue;
            }
            Block block{line, line};
            while (block.end < count && partner(block.end) < 0)
                ++block.end;
            block = place(block);
            line = std::max(block.end, line + 1);
        }
    }

private:
    int partner(int line) const { return m_partners[static_cast<std::size_t>(line)]; }
    const block_places::Line &at(int line) const { return m_lines[static_cast<std::size_t>(line)]; }
    void pair(int line, int other)
    {
        m_partners[static_cast<std::size_t>(line)] = other;
        m_others[static_cast<std::size_t>(other)] = line;
    }

    // The equal line above the block becomes its first one, and its last one goes with the partner of that.
    bool moveUp(Block &block)
    {
        if (block.first == 0 || partner(block.first - 1) < 0 || at(block.first - 1).number != at(block.end - 1).number)
            return false;
        const int other = partner(block.first - 1);
        m_partners[static_cast<std::size_t>(block.first - 1)] = -1;
        pair(block.end - 1, other);
        --block.first;
        --block.end;
        return true;
    }

    bool moveDown(Block &block)
    {
        const int count = static_cast<int>(m_lines.size());
        if (block.end == count || partner(block.end) < 0 || at(block.end).number != at(block.first).number)
            return false;
        const int other = partner(block.end);
        m_partners[static_cast<std::size_t>(block.end)] = -1;
        pair(block.first, other);
        ++block.first;
        ++block.end;
        return true;
    }

    // Larger is better.
    int worth(const Block &block) const
    {
        const int count = static_cast<int>(m_lines.size());
        // Beside another block of this text or of the other one, both are one difference.
        const bool joins = (block.first > 0 && partner(block.first - 1) < 0) || (block.end < count && partner(block.end) < 0)
                           || hasGap(block.first > 0 ? partner(block.first - 1) : -1, block.end < count ? partner(block.end) : static_cast<int>(m_others.size()));
        const bool startsWhole = block.first == 0 || at(block.first - 1).isEmpty;
        const bool endsWhole = block.end == count || at(block.end - 1).isEmpty || at(block.end).isEmpty;
        constexpr int ofJoin = 1000000;
        constexpr int ofWhole = 100000;
        constexpr int widest = 1000;
        const int indent = at(block.first).isEmpty ? widest : std::min(at(block.first).indent, widest);
        return (joins ? ofJoin : 0) + (startsWhole ? ofWhole : 0) + (endsWhole ? ofWhole : 0) + (startsWhole && endsWhole && !at(block.first).isEmpty ? ofWhole : 0) - indent;
    }

    // Whether the other text has lines of its own between two of its lines.
    static bool hasGap(int above, int below) { return below - above > 1; }

    Block place(Block block)
    {
        int moved = 0;
        while (moved < furthest && moveUp(block))
            ++moved;
        // From the highest place down; of equally good ones the lowest.
        int best = 0;
        int most = worth(block);
        int down = 0;
        while (down < 2 * furthest && moveDown(block)) {
            ++down;
            if (const int now = worth(block); now >= most) {
                most = now;
                best = down;
            }
        }
        for (; down > best; --down)
            moveUp(block);
        while (block.end < static_cast<int>(m_lines.size()) && partner(block.end) < 0)
            ++block.end;
        return block;
    }

    const std::vector<block_places::Line> &m_lines;
    std::vector<int> &m_partners;
    std::vector<int> &m_others;
};

} // namespace

void block_places::choose(const std::vector<Line> &lines, std::vector<int> &partners, std::vector<int> &others)
{
    Chooser(lines, partners, others).run();
}

} // namespace chrono_text
