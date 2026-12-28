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

#include "compare/compare_look.h"
#include "theme_editor/sample_spot.h"

#include <array>
#include <vector>

class QPainter;
class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// sample_compare.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

struct TextTheme;

// The lines of a sample that look like those of two compared files, and the empty space below the last of them.
class SampleCompare
{
public:
    using Lines = std::array<int, compare_look::marks>;

    // `lines`: an added, a removed, a changed and a moved one.
    SampleCompare(ScintillaEditBase *area, const Lines &lines);

    void show(const TextTheme &theme);
    // Over the text area.
    void paintSpace(QPainter &painter) const;
    std::vector<SampleSpot> spots() const;

private:
    QRect space() const;

    ScintillaEditBase *m_area;
    Lines m_lines;
    CompareLook m_look;
};

} // namespace chrono_text
