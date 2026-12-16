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

#include <QWidget>

#include <vector>

class QToolButton;

// --- Version ------------------------------------------------------------
// toolbar_row.h 0.2.87

// --- Version history ----------------------------------------------------
// v0.2.87: Initial release

namespace chrono_text {

class ToolbarButton;

// The buttons of the toolbar in one row, with a line between their groups. It needs no more room than the button for the rest.
class ToolbarRow : public QWidget
{
    Q_OBJECT

public:
    explicit ToolbarRow(QWidget *parent = nullptr);

    void add(ToolbarButton *button);
    const std::vector<ToolbarButton *> &buttons() const { return m_buttons; }
    QToolButton *moreButton() const { return m_more; }
    // The side of an icon, in pixels of now.
    void setIconSide(int side);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void resizeEvent(QResizeEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    int buttonSide() const;
    int between() const;  // the room of a line between two groups
    void place();
    void showMore();

    std::vector<ToolbarButton *> m_buttons;
    QToolButton *m_more;
    std::vector<int> m_lines;  // where they stand
    int m_side = 16;
};

} // namespace chrono_text
