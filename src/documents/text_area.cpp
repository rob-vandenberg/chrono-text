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

#include "documents/text_area.h"

#include "documents/line_gaps.h"
#include <QPainter>
#include <Scintilla.h>

#include <algorithm>

// --- Version ------------------------------------------------------------
// text_area.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.3.186: Initial release

namespace chrono_text {

void TextArea::setLineFrame(const std::optional<QColor> &color, int width)
{
    if (color == m_frame && width == m_width)
        return;
    m_frame = color;
    m_width = width;
    viewport()->update();
}

void TextArea::paintEvent(QPaintEvent *event)
{
    ScintillaEditBase::paintEvent(event);
    if (const LineGaps *gaps = LineGaps::find(this); gaps != nullptr) {
        QPainter painter(viewport());
        gaps->paint(painter);
    }
    if (!m_frame || (send(SCI_GETFOCUS) == 0 && send(SCI_GETCARETLINEVISIBLEALWAYS) == 0))
        return;
    const auto ask = [this](unsigned int message, Scintilla::sptr_t value = 0) { return static_cast<int>(send(message, static_cast<Scintilla::uptr_t>(value))); };
    const int line = ask(SCI_LINEFROMPOSITION, send(SCI_GETCURRENTPOS));
    if (ask(SCI_GETLINEVISIBLE, line) == 0)
        return;
    int left = ask(SCI_GETMARGINLEFT);
    for (int margin = 0; margin < ask(SCI_GETMARGINS); ++margin)
        left += ask(SCI_GETMARGINWIDTHN, margin);
    const int height = ask(SCI_TEXTHEIGHT, line);
    const int top = (ask(SCI_VISIBLEFROMDOCLINE, line) - ask(SCI_GETFIRSTVISIBLELINE)) * height;
    const QRect around(left, top, viewport()->width() - ask(SCI_GETMARGINRIGHT) - left, ask(SCI_WRAPCOUNT, line) * height);
    // Never so wide that it covers the letters.
    constexpr int partOfLine = 3;
    const int width = std::clamp(m_width, 1, std::max(1, height / partOfLine));
    QPainter painter(viewport());
    painter.fillRect(QRect(around.left(), around.top(), around.width(), width), *m_frame);
    painter.fillRect(QRect(around.left(), around.bottom() + 1 - width, around.width(), width), *m_frame);
    painter.fillRect(QRect(around.left(), around.top(), width, around.height()), *m_frame);
    painter.fillRect(QRect(around.right() + 1 - width, around.top(), width, around.height()), *m_frame);
}

} // namespace chrono_text
