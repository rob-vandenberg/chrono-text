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

#include "theme_editor/sample_spot.h"

#include <array>
#include <optional>
#include <utility>
#include <vector>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// sample_marks.h 0.2.100

// --- Version history ----------------------------------------------------
// v0.2.100: Initial release

namespace chrono_text {

// What every sample has besides its text: the signs in its margins, its indent guides, a lit pair of brackets and a bracket without a partner.
class SampleMarks
{
public:
    // The lines with a sign. The changes: changed, saved, undone, partly undone.
    struct Lines {
        int bookmark = 0;
        std::array<int, 4> changes{1, 2, 3, 4};
    };

    explicit SampleMarks(ScintillaEditBase *area);

    void setLines(const Lines &lines) { m_lines = lines; }
    // Once the text is there: how deep a guide stands, so that the sample has one.
    void fitGuides();
    // The text loses what the last show() did to its colors; before it is colored again.
    void clear();
    // The text has its colors. `selected`: the words that are selected; a bracket there couldn't be seen. `hasSignsAtAll`: the fold signs light up where
    // the caret is.
    void show(const std::pair<int, int> &selected, bool lightsFolds);

    // The smallest ones first: the first that a point is in, is what is seen there.
    std::vector<SampleSpot> spots(int caret) const;
    // The style of the language below the bracket without a partner; empty elsewhere.
    std::optional<int> styleAt(int position) const;

private:
    void findBrackets(const std::pair<int, int> &selected);
    bool isSeenElsewhere(int position, int partner) const;
    void setStyle(int position, int style);
    void addMargins(std::vector<SampleSpot> &spots, int caret) const;
    void addGuides(std::vector<SampleSpot> &spots) const;

    ScintillaEditBase *m_area;
    Lines m_lines;
    std::pair<int, int> m_pair{-1, -1};
    int m_alone = -1;
    int m_styleOfAlone = 0;
    bool m_lightsFolds = false;
};

} // namespace chrono_text
