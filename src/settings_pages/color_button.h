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

#include <QColor>
#include <QPushButton>

#include <optional>

// --- Version ------------------------------------------------------------
// color_button.h 0.2.101

// --- Version history ----------------------------------------------------
// v0.2.101: Initial release

namespace chrono_text {

// A button that shows a color: its code, and right of it a circle. While the button is disabled the code is grey, and the circle keeps its color.
class ColorButton : public QPushButton
{
    Q_OBJECT

public:
    explicit ColorButton(QWidget *parent = nullptr);

    // Without a color the button is empty.
    void show(const std::optional<QColor> &color);
    const std::optional<QColor> &shown() const { return m_color; }

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    std::optional<QColor> m_color;
};

} // namespace chrono_text
