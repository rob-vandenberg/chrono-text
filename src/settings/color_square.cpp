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

#include "settings/color_square.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/window_colours.h"

#include <QPainter>
#include <QPixmap>

// --- Version ------------------------------------------------------------
// color_square.cpp 1.1.153

// --- Version history ----------------------------------------------------
// v1.1.153: The border in the colour of group borders
// v1.0.133: Uses the Chrono C++ library
// v0.2.101: Empty without a color
// v0.2.94: Initial release

namespace chrono_text {

QIcon colorSquare(const QColor &color)
{
    constexpr int side = 16;  // pixels at 100%
    QPixmap picture(scaledSize(side), scaledSize(side));
    picture.fill(color.isValid() ? color : QColor(Qt::transparent));
    QPainter painter(&picture);
    painter.setPen(coloursOf(nullptr).colour(ColourRole::GroupBorder));
    painter.drawRect(picture.rect().adjusted(0, 0, -1, -1));
    return picture;
}

} // namespace chrono_text
