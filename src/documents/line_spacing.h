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

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// line_spacing.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.0.148: Line spacing: 0 to 20 pixels added at the normal zoom, in place of a line height in percent
// v0.2.116: Steps of 5
// v0.2.114: Initial release

namespace chrono_text {

// The room between the lines of a text: pixels added to every line at the normal zoom, half above and half below the
// letters. Zooming scales them with the text, so 4 at 11 points are 8 at 22 points.
namespace line_spacing {

constexpr int least = 0;
constexpr int most = 20;
constexpr int step = 1;

// Gives a text area this room between its lines, also after a change of the zoom.
void set(ScintillaEditBase *area, int pixels);
// A line is at least this high, in pixels of now; 0: as high as it is by itself.
void setLeastLine(ScintillaEditBase *area, int height);
// The height of a line by itself.
int ownLine(const ScintillaEditBase *area);
// The height of a line without the extra room, for what is as large as the letters.
int ofText(const ScintillaEditBase *area);
// The height of the whole line, right also while the zoom changes.
int ofLine(ScintillaEditBase *area);

} // namespace line_spacing

// Belongs to a text area with room between its lines.
class LineSpacing : public QObject
{
    Q_OBJECT

public:
    static LineSpacing *find(const ScintillaEditBase *area);
    explicit LineSpacing(ScintillaEditBase *area);

    void setPixels(int pixels);
    void setLeast(int height);
    // The pixels it adds by itself, at the zoom of now.
    int extra() const;
    void fit();

private:
    ScintillaEditBase *m_area;
    int m_pixels = line_spacing::least;
    int m_least = 0;
};

} // namespace chrono_text
