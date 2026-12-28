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

#include "documents/line_spacing.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <algorithm>
#include <cmath>

// --- Version ------------------------------------------------------------
// line_spacing.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.0.148: Line spacing: pixels added at the normal zoom, scaled with the text when it is zoomed
// v0.2.114: Initial release

namespace chrono_text {

namespace line_spacing {

void set(ScintillaEditBase *area, int pixels)
{
    LineSpacing *own = LineSpacing::find(area);
    if (own == nullptr) {
        if (pixels == least)
            return;
        own = new LineSpacing(area);
    }
    own->setPixels(pixels);
}

void setLeastLine(ScintillaEditBase *area, int height)
{
    LineSpacing *own = LineSpacing::find(area);
    if (own == nullptr) {
        if (height == 0)
            return;
        own = new LineSpacing(area);
    }
    own->setLeast(height);
}

int ownLine(const ScintillaEditBase *area)
{
    const LineSpacing *own = LineSpacing::find(area);
    return ofText(area) + (own == nullptr ? 0 : own->extra());
}

int ofText(const ScintillaEditBase *area)
{
    return static_cast<int>(area->send(SCI_TEXTHEIGHT) - area->send(SCI_GETEXTRAASCENT) - area->send(SCI_GETEXTRADESCENT));
}

int ofLine(ScintillaEditBase *area)
{
    if (LineSpacing *own = LineSpacing::find(area); own != nullptr)
        own->fit();
    return static_cast<int>(area->send(SCI_TEXTHEIGHT));
}

} // namespace line_spacing

LineSpacing *LineSpacing::find(const ScintillaEditBase *area)
{
    return area->findChild<LineSpacing *>(Qt::FindDirectChildrenOnly);
}

LineSpacing::LineSpacing(ScintillaEditBase *area)
    : QObject(area)
    , m_area(area)
{
    connect(area, &ScintillaEditBase::zoom, this, &LineSpacing::fit);
}

void LineSpacing::setPixels(int pixels)
{
    m_pixels = std::clamp(pixels, line_spacing::least, line_spacing::most);
    fit();
}

void LineSpacing::setLeast(int height)
{
    m_least = height;
    fit();
}

int LineSpacing::extra() const
{
    // The zoom adds whole points to every size, never below one point, as Scintilla does: the room grows with the letters.
    constexpr double perPoint = SC_FONT_SIZE_MULTIPLIER;
    constexpr double leastZoomed = 1;  // points
    const double normal = static_cast<double>(m_area->send(SCI_STYLEGETSIZEFRACTIONAL, STYLE_DEFAULT)) / perPoint;
    const double zoomed = std::max(normal + static_cast<double>(m_area->send(SCI_GETZOOM)), leastZoomed);
    return normal > 0 ? static_cast<int>(std::lround(m_pixels * zoomed / normal)) : m_pixels;
}

void LineSpacing::fit()
{
    const int own = this->extra();
    const int extra = std::max(own, m_least - line_spacing::ofText(m_area));
    const int above = extra / 2;
    const int below = extra - above;
    if (m_area->send(SCI_GETEXTRAASCENT) != above)
        m_area->send(SCI_SETEXTRAASCENT, static_cast<Scintilla::uptr_t>(above));
    if (m_area->send(SCI_GETEXTRADESCENT) != below)
        m_area->send(SCI_SETEXTRADESCENT, static_cast<Scintilla::uptr_t>(below));
}

} // namespace chrono_text
