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

#include "recording_sign.h"

#include "language_switch.h"
#include "chrono/look/scaled_sizes.h"
#include "chrono_library.h"
#include "chrono/look/window_colours.h"

#include <QMouseEvent>
#include <QPainter>

// --- Version ------------------------------------------------------------
// recording_sign.cpp 1.1.153

// --- Version history ----------------------------------------------------
// v1.1.153: In the colour of messages about danger
// v1.0.133: Uses the Chrono C++ library
// v0.2.109: Also says that a macro runs
// v0.2.106: Initial release

namespace chrono_text {

RecordingSign::RecordingSign(QWidget *parent)
    : QLabel(parent)
{
    constexpr int beside = 8;
    setObjectName(QStringLiteral("recording"));
    setContentsMargins(beside, 0, beside, 0);
    showTranslated(this, [this] { setRunning(m_isRunning); });
}

void RecordingSign::setRunning(bool isRunning)
{
    m_isRunning = isRunning;
    setText(isRunning ? tr("Macro running ...  (press Esc to abort)") : tr("Recording"));
    setCursor(isRunning ? Qt::ArrowCursor : Qt::PointingHandCursor);
}

void RecordingSign::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setPen(coloursOf(this).colour(ColourRole::MessageDanger));
    painter.drawText(contentsRect(), Qt::AlignCenter, text());
}

void RecordingSign::mousePressEvent(QMouseEvent *event)
{
    event->accept();  // else its release goes elsewhere
}

void RecordingSign::mouseReleaseEvent(QMouseEvent *event)
{
    if (!m_isRunning && event->button() == Qt::LeftButton && rect().contains(event->position().toPoint()))
        emit clicked();
}

} // namespace chrono_text
