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
// line_height.h 0.2.116

// --- Version history ----------------------------------------------------
// v0.2.116: Steps of 5
// v0.2.114: Initial release

namespace chrono_text {

// How high the lines of a text are, in percent of the height that the font asks for. The extra room comes above and below the letters.
namespace line_height {

constexpr int least = 100;
constexpr int most = 200;
constexpr int step = 5;

// Gives a text area lines of this height, also after a change of the zoom.
void set(ScintillaEditBase *area, int percent);
// The height of a line without the extra room, for what is as large as the letters.
int ofText(const ScintillaEditBase *area);
// The height of the whole line, right also while the zoom changes.
int ofLine(ScintillaEditBase *area);

} // namespace line_height

// Belongs to a text area whose lines are higher.
class LineHeight : public QObject
{
    Q_OBJECT

public:
    static LineHeight *find(const ScintillaEditBase *area);
    explicit LineHeight(ScintillaEditBase *area);

    void setPercent(int percent);
    void fit();

private:
    ScintillaEditBase *m_area;
    int m_percent = line_height::least;
};

} // namespace chrono_text
