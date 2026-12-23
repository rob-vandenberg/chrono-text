// SPDX-License-Identifier: AGPL-3.0-only
//
// A list in a window that is as high as what is in it, and scrolls once that is more than a certain height.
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

#include <QScrollArea>

// --- Version ------------------------------------------------------------
// fitting_list.h 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: Initial release

namespace chrono_text {

// Shows all that is in it, without a scroll bar, as long as that is no higher than `mostHeight` (at 100%). Its texts take more lines in a
// narrower window, and the window then grows with it. It is never narrower than `leastWidth` (at 100%), nor than what is in it. A higher
// list gets a scroll bar, and more room when the window is made higher.
class FittingList : public QScrollArea
{
    Q_OBJECT

public:
    // Takes `contents`, complete with what is in them.
    FittingList(QWidget *contents, int leastWidth, int mostHeight, QWidget *parent = nullptr);

    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int width) const override;
    QSize minimumSizeHint() const override;
    QSize sizeHint() const override;

protected:
    bool event(QEvent *event) override;

private:
    int wholeHeight(int width) const;

    int m_leastWidth;
    int m_mostHeight;
};

} // namespace chrono_text
