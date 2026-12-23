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

#include "documents/pending_changes_dot.h"
#include "settings/application_color.h"

#include "chrono/look/program_scale.h"
#include "chrono_library.h"

#include <QPainter>

// --- Version ------------------------------------------------------------
// pending_changes_dot.cpp 1.2.161

// --- Version history ----------------------------------------------------
// v1.2.161: No color of the interface in the code: from src/ui-themes and the base colours
// v1.0.133: Uses the Chrono C++ library
// v0.2.82: A ring around it on a tab with a color
// v0.1.67: Initial release

namespace chrono_text {

namespace {

constexpr int dotSize = 11;  // pixels at 100%
constexpr int ringWidth = 2;

} // namespace

PendingChangesDot::PendingChangesDot(QWidget *parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_TransparentForMouseEvents);  // a click on it is one on the tab
    setRing({});
}

QColor PendingChangesDot::color()
{
    return applicationColor("unsaved_changes_dot");
}

void PendingChangesDot::setRing(const QColor &color)
{
    m_ring = color;
    const int side = scaledSize(dotSize) + (color.isValid() ? 2 * scaledSize(ringWidth) : 0);
    resize(side, side);
    update();
}

void PendingChangesDot::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    draw(painter, rect());
}

void PendingChangesDot::draw(QPainter &painter, const QRect &place) const
{
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    if (m_ring.isValid()) {
        painter.setBrush(m_ring);
        painter.drawEllipse(QRectF(place));
    }
    const int ring = m_ring.isValid() ? scaledSize(ringWidth) : 0;
    painter.setBrush(color());
    painter.drawEllipse(QRectF(place).adjusted(ring, ring, -ring, -ring));
}

} // namespace chrono_text
