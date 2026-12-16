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

#include "settings/program_scale.h"

#include <QPainter>

// --- Version ------------------------------------------------------------
// pending_changes_dot.cpp 0.1.67

// --- Version history ----------------------------------------------------
// v0.1.67: Initial release

namespace chrono_text {

namespace {

constexpr int dotSize = 11;  // pixels at 100%
constexpr QColor dotColor(0x50, 0x50, 0xFF);

} // namespace

PendingChangesDot::PendingChangesDot(QWidget *parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_TransparentForMouseEvents);  // a click on it is one on the tab
    resize(scaledSize(dotSize), scaledSize(dotSize));
}

void PendingChangesDot::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(dotColor);
    painter.drawEllipse(QRectF(rect()));
}

} // namespace chrono_text
