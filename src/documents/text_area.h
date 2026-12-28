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

#include <ScintillaEditBase.h>

#include <QColor>

#include <optional>

// --- Version ------------------------------------------------------------
// text_area.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.3.186: Initial release

namespace chrono_text {

// The text area of a document, with a frame around the line with the caret. Scintilla itself draws a frame there or a background, never both.
class TextArea : public ScintillaEditBase
{
    Q_OBJECT

public:
    using ScintillaEditBase::ScintillaEditBase;

    // Without a color there is no frame. It is drawn where Scintilla draws the line of the caret.
    void setLineFrame(const std::optional<QColor> &color, int width);
    // Pixels that the text leaves free above it and at its right.
    void setRoomBeside(int pixels) { setViewportMargins(0, 0, pixels, 0); }
    int roomBeside() const { return viewportMargins().right(); }
protected:
    void paintEvent(QPaintEvent *event) override;

private:
    std::optional<QColor> m_frame;
    int m_width = 1;
};

} // namespace chrono_text
