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

#include "compare/line_partners.h"

#include <algorithm>
#include <cmath>

// --- Version ------------------------------------------------------------
// line_partners.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

namespace {

constexpr double leastWork = 50;

double meanSize(const std::vector<LineWords> &lines, int from, int to)
{
    double sum = 0;
    for (int line = from; line < to; ++line)
        sum += lines[static_cast<std::size_t>(line)].size();
    return sum / (to - from);
}

} // namespace

std::vector<std::pair<int, int>> LinePartners::find(const std::vector<LineWords> &removed, const std::vector<LineWords> &added)
{
    const Block all{0, static_cast<int>(removed.size()), 0, static_cast<int>(added.size())};
    std::vector<std::pair<int, int>> byWords;
    find(removed, added, all, false, byWords);
    // What is left between those pairs is looked at letter by letter.
    std::vector<std::pair<int, int>> pairs;
    int left = 0;
    int top = 0;
    byWords.emplace_back(all.right, all.bottom);
    for (const auto &[line, other] : byWords) {
        find(removed, added, {left, line, top, other}, true, pairs);
        pairs.emplace_back(line, other);
        left = line + 1;
        top = other + 1;
    }
    pairs.pop_back();
    return pairs;
}

void LinePartners::find(const std::vector<LineWords> &removed, const std::vector<LineWords> &added, const Block &block, bool byLetters,
                        std::vector<std::pair<int, int>> &pairs)
{
    const int rows = block.right - block.left;
    const int columns = block.bottom - block.top;
    if (rows <= 0 || columns <= 0 || m_progress.isCancelled || m_work <= 0)
        return;
    // Of a large block only the lines at about the same height are compared: a band along the diagonal.
    constexpr double mostCells = 4e6;
    constexpr double mostWork = 1.5e9;
    const double work = std::max(leastWork, byLetters ? meanSize(removed, block.left, block.right) * meanSize(added, block.top, block.bottom) : 0);  // for two lines
    const double room = std::min(mostCells, std::min(mostWork, m_work) / work);
    const int band = static_cast<double>(rows) * columns <= room ? columns : std::max(1, static_cast<int>(room / rows));
    const int width = std::min(columns, band);
    const auto start = [&](int row) {
        return width == columns ? 0 : std::clamp(static_cast<int>(static_cast<double>(row) * columns / rows) - width / 2, 0, columns - width);
    };
    m_work -= static_cast<double>(rows) * width * work;
    enum Step : unsigned char { Down, Across, Both };
    std::vector<Step> steps(static_cast<std::size_t>(rows) * static_cast<std::size_t>(width), Down);
    // The most from a place to the end: of the row below, and of this one.
    std::vector<double> below(static_cast<std::size_t>(columns) + 2, 0);
    std::vector<double> here(below.size(), 0);
    int lastFrom = start(rows - 1);
    for (int row = rows - 1; row >= 0; --row) {
        if (m_progress.isCancelled)
            return;
        const int from = start(row);
        const LineWords &line = removed[static_cast<std::size_t>(block.left + row)];
        // Right of the band nothing more is found in this row, and left of the band of the row below nothing in that one.
        here[static_cast<std::size_t>(from + width)] = below[static_cast<std::size_t>(from + width)];
        for (int column = from; column < lastFrom; ++column)
            below[static_cast<std::size_t>(column)] = below[static_cast<std::size_t>(lastFrom)];
        lastFrom = from;
        for (int column = from + width - 1; column >= from; --column) {
            const auto at = static_cast<std::size_t>(column);
            const LineWords &other = added[static_cast<std::size_t>(block.top + column)];
            Step step = Down;
            double most = below[at];
            if (here[at + 1] > most) {
                most = here[at + 1];
                step = Across;
            }
            const double rest = below[at + 1];
            const double highest = byLetters ? std::min(line.size(), other.size()) + 1.0 : LineWords::highestLikeness(line, other) + 1;
            // Of equally good partners the first.
            if (highest > 1 || line.size() == 0) {
                if (highest + rest >= most) {
                    if (const double likeness = LineWords::likeness(line, other, byLetters); likeness > 0 && likeness + rest >= most) {
                        most = likeness + rest;
                        step = Both;
                    }
                }
            }
            here[at] = most;
            steps[static_cast<std::size_t>(row) * static_cast<std::size_t>(width) + static_cast<std::size_t>(column - from)] = step;
        }
        std::swap(here, below);
    }
    int column = 0;
    for (int row = 0; row < rows && column < columns;) {
        const int from = start(row);
        if (column < from) {
            column = from;
            continue;
        }
        const Step step = column >= from + width ? Down : steps[static_cast<std::size_t>(row) * static_cast<std::size_t>(width) + static_cast<std::size_t>(column - from)];
        if (step == Both)
            pairs.emplace_back(block.left + row, block.top + column++);
        if (step == Across)
            ++column;
        else
            ++row;
    }
}

} // namespace chrono_text
