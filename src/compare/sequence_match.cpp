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

#include "compare/sequence_match.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_set>

// --- Version ------------------------------------------------------------
// sequence_match.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

namespace {

// A part of both rows.
struct Box {
    int left;
    int right;
    int top;
    int bottom;
};

struct Point {
    int x;
    int y;
};

// Walks through the grid of both rows from two corners at once, along diagonals (x - y), until the walks meet: that point is on a shortest way.
class Matcher
{
public:
    Matcher(const std::vector<int> &first, const std::vector<int> &second, const std::atomic<bool> &isCancelled)
        : m_first(first)
        , m_second(second)
        , m_isCancelled(isCancelled)
        , m_partners(first.size(), -1)
        , m_offset(static_cast<int>(second.size()) + 2)
        , m_forward(first.size() + second.size() + 4)
        , m_backward(m_forward.size())
        , m_mostSteps(stepsFor(first.size() + second.size()))
    {
    }

    std::vector<int> run()
    {
        std::vector<Box> open{{0, static_cast<int>(m_first.size()), 0, static_cast<int>(m_second.size())}};
        while (!open.empty() && !m_isCancelled) {
            Box box = open.back();
            open.pop_back();
            while (box.left < box.right && box.top < box.bottom && same(box.left, box.top))
                m_partners[static_cast<std::size_t>(box.left++)] = box.top++;
            while (box.left < box.right && box.top < box.bottom && same(box.right - 1, box.bottom - 1))
                m_partners[static_cast<std::size_t>(--box.right)] = --box.bottom;
            if (box.left == box.right || box.top == box.bottom)
                continue;
            const Point middle = meet(box);
            open.push_back({box.left, middle.x, box.top, middle.y});
            open.push_back({middle.x, box.right, middle.y, box.bottom});
        }
        return std::move(m_partners);
    }

private:
    // So many that rows with nothing in common are done in a few seconds.
    static int stepsFor(std::size_t length)
    {
        constexpr double work = 6e8;
        constexpr double fewest = 200;
        constexpr double most = 6000;
        return static_cast<int>(std::clamp(work / static_cast<double>(length + 1), fewest, most));
    }

    bool same(int x, int y) const { return m_first[static_cast<std::size_t>(x)] == m_second[static_cast<std::size_t>(y)]; }
    int &forward(int diagonal) { return m_forward[static_cast<std::size_t>(diagonal + m_offset)]; }
    int &backward(int diagonal) { return m_backward[static_cast<std::size_t>(diagonal + m_offset)]; }

    // Never a corner of the box, so that both parts are smaller than it.
    Point meet(const Box &box)
    {
        const int width = box.right - box.left;
        const int lowest = box.left - box.bottom;  // the diagonals of the box
        const int highest = box.right - box.top;
        const int start = box.left - box.top;
        const int end = box.right - box.bottom;
        const bool meetsForward = ((start - end) % 2) != 0;
        constexpr int nowhere = -1;
        const int beyond = box.left + width + 1;
        forward(start) = box.left;
        backward(end) = box.right;
        int forwardLow = start, forwardHigh = start, backwardLow = end, backwardHigh = end;
        for (int steps = 1;; ++steps) {
            forwardLow > lowest ? forward(--forwardLow - 1) = nowhere : ++forwardLow;
            forwardHigh < highest ? forward(++forwardHigh + 1) = nowhere : --forwardHigh;
            for (int diagonal = forwardHigh; diagonal >= forwardLow; diagonal -= 2) {
                int x = std::max(forward(diagonal - 1) + 1, forward(diagonal + 1));
                while (x < box.right && x - diagonal < box.bottom && same(x, x - diagonal))
                    ++x;
                forward(diagonal) = x;
                if (meetsForward && diagonal >= backwardLow && diagonal <= backwardHigh && backward(diagonal) <= x)
                    return inside(box, x, diagonal);
            }
            backwardLow > lowest ? backward(--backwardLow - 1) = beyond : ++backwardLow;
            backwardHigh < highest ? backward(++backwardHigh + 1) = beyond : --backwardHigh;
            for (int diagonal = backwardHigh; diagonal >= backwardLow; diagonal -= 2) {
                int x = std::min(backward(diagonal - 1), backward(diagonal + 1) - 1);
                while (x > box.left && x - diagonal > box.top && same(x - 1, x - diagonal - 1))
                    --x;
                backward(diagonal) = x;
                if (!meetsForward && diagonal >= forwardLow && diagonal <= forwardHigh && x <= forward(diagonal))
                    return inside(box, x, diagonal);
            }
            constexpr int betweenLooks = 64;
            if (steps >= m_mostSteps || (steps % betweenLooks == 0 && m_isCancelled))
                return furthest(box, forwardLow, forwardHigh, backwardLow, backwardHigh);
        }
    }

    static Point inside(const Box &box, int x, int diagonal)
    {
        const int across = std::clamp(x, box.left, box.right);
        return {across, std::clamp(across - diagonal, box.top, box.bottom)};
    }

    // Too much work for the best answer: where one of the walks came furthest.
    Point furthest(const Box &box, int forwardLow, int forwardHigh, int backwardLow, int backwardHigh)
    {
        Point best{box.left, box.top};
        int way = 0;
        for (int diagonal = forwardLow; diagonal <= forwardHigh; diagonal += 2) {
            const Point point = inside(box, forward(diagonal), diagonal);
            if (const int gone = point.x - box.left + point.y - box.top; gone > way) {
                way = gone;
                best = point;
            }
        }
        for (int diagonal = backwardLow; diagonal <= backwardHigh; diagonal += 2) {
            const Point point = inside(box, backward(diagonal), diagonal);
            if (const int gone = box.right - point.x + box.bottom - point.y; gone > way) {
                way = gone;
                best = point;
            }
        }
        return best;
    }

    const std::vector<int> &m_first;
    const std::vector<int> &m_second;
    const std::atomic<bool> &m_isCancelled;
    std::vector<int> m_partners;
    int m_offset;
    std::vector<int> m_forward;   // per diagonal how far the walk from the start came
    std::vector<int> m_backward;  // and that from the end
    int m_mostSteps;
};

// The places of what is in the other row too: nothing else can be in the row in common.
std::vector<int> shared(const std::vector<int> &row, const std::vector<int> &other)
{
    const std::unordered_set<int> there(other.begin(), other.end());
    std::vector<int> places;
    for (std::size_t place = 0; place < row.size(); ++place) {
        if (there.count(row[place]) != 0)
            places.push_back(static_cast<int>(place));
    }
    return places;
}

std::vector<int> at(const std::vector<int> &row, const std::vector<int> &places)
{
    std::vector<int> numbers;
    numbers.reserve(places.size());
    for (const int place : places)
        numbers.push_back(row[static_cast<std::size_t>(place)]);
    return numbers;
}

} // namespace

std::vector<int> sequence_match::find(const std::vector<int> &first, const std::vector<int> &second, const std::atomic<bool> &isCancelled)
{
    const std::vector<int> firstPlaces = shared(first, second);
    const std::vector<int> secondPlaces = shared(second, first);
    const std::vector<int> firstShared = at(first, firstPlaces);
    const std::vector<int> secondShared = at(second, secondPlaces);
    const std::vector<int> found = Matcher(firstShared, secondShared, isCancelled).run();
    std::vector<int> partners(first.size(), -1);
    for (std::size_t place = 0; place < found.size(); ++place) {
        if (found[place] >= 0)
            partners[static_cast<std::size_t>(firstPlaces[place])] = secondPlaces[static_cast<std::size_t>(found[place])];
    }
    return partners;
}

} // namespace chrono_text
