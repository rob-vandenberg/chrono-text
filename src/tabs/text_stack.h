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

#include <QStackedWidget>

// --- Version ------------------------------------------------------------
// text_stack.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

// The text areas of one area of tabs, of which one shows, with a border around it. A comparison can have it start lower.
class TextStack : public QStackedWidget
{
    Q_OBJECT

public:
    explicit TextStack(QWidget *parent = nullptr);

    void setBorder(int pixels);
    // The text area itself can't have it: Scintilla draws wrongly when its viewport doesn't start at its top.
    void setRoomAbove(int pixels);
    int roomAbove() const { return m_above; }
    // Within the border, with the room above.
    QRect inside() const;

private:
    void take();

    int m_border = 0;
    int m_above = 0;
};

} // namespace chrono_text
