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

#include "documents/line_height.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <algorithm>
#include <cmath>

// --- Version ------------------------------------------------------------
// line_height.cpp 0.2.114

// --- Version history ----------------------------------------------------
// v0.2.114: Initial release

namespace chrono_text {

namespace line_height {

void set(ScintillaEditBase *area, int percent)
{
    LineHeight *own = LineHeight::find(area);
    if (own == nullptr) {
        if (percent == least)
            return;
        own = new LineHeight(area);
    }
    own->setPercent(percent);
}

int ofText(const ScintillaEditBase *area)
{
    return static_cast<int>(area->send(SCI_TEXTHEIGHT) - area->send(SCI_GETEXTRAASCENT) - area->send(SCI_GETEXTRADESCENT));
}

int ofLine(ScintillaEditBase *area)
{
    if (LineHeight *own = LineHeight::find(area); own != nullptr)
        own->fit();
    return static_cast<int>(area->send(SCI_TEXTHEIGHT));
}

} // namespace line_height

LineHeight *LineHeight::find(const ScintillaEditBase *area)
{
    return area->findChild<LineHeight *>(Qt::FindDirectChildrenOnly);
}

LineHeight::LineHeight(ScintillaEditBase *area)
    : QObject(area)
    , m_area(area)
{
    connect(area, &ScintillaEditBase::zoom, this, &LineHeight::fit);
}

void LineHeight::setPercent(int percent)
{
    m_percent = std::clamp(percent, line_height::least, line_height::most);
    fit();
}

void LineHeight::fit()
{
    constexpr double whole = 100;
    const int extra = static_cast<int>(std::lround(line_height::ofText(m_area) * (m_percent - whole) / whole));
    const int above = extra / 2;
    const int below = extra - above;
    if (m_area->send(SCI_GETEXTRAASCENT) != above)
        m_area->send(SCI_SETEXTRAASCENT, static_cast<Scintilla::uptr_t>(above));
    if (m_area->send(SCI_GETEXTRADESCENT) != below)
        m_area->send(SCI_SETEXTRADESCENT, static_cast<Scintilla::uptr_t>(below));
}

} // namespace chrono_text
