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

#include "compare/line_words.h"

#include <utility>

// --- Version ------------------------------------------------------------
// line_partners.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

// Finds the changed lines in a block of lines that were removed and a block that was added at the same place.
class LinePartners
{
public:
    explicit LinePartners(const CompareProgress &progress) : m_progress(progress) {}

    // The pairs of lines that are alike, in the order of both blocks: those that have the most in common together.
    std::vector<std::pair<int, int>> find(const std::vector<LineWords> &removed, const std::vector<LineWords> &added);

private:
    struct Block {
        int left;
        int right;
        int top;
        int bottom;
    };
    void find(const std::vector<LineWords> &removed, const std::vector<LineWords> &added, const Block &block, bool byLetters, std::vector<std::pair<int, int>> &pairs);

    const CompareProgress &m_progress;
    double m_work = 4e9;  // the steps that may still be taken, for the whole text: some seconds
};

} // namespace chrono_text
