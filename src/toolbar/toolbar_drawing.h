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

#include "toolbar/toolbar_look.h"

#include <QIcon>

// --- Version ------------------------------------------------------------
// toolbar_drawing.h 1.2.161

// --- Version history ----------------------------------------------------
// v1.2.161: No color of the interface in the code: from src/ui-themes and the base colours
// v0.2.87: Initial release

namespace chrono_text {

// The two colors of a drawing that isn't Standard.
struct DrawingColors {
    QColor body;
    QColor part;
};

// A button's icon from art/toolbar/<style>/<name>.svg, sharp at every size, with its own gray form.
QIcon toolbarDrawing(const QString &name, IconStyle style, const DrawingColors &colors);

// A named color, readable on the toolbar of the theme in use; not for Default, Accent and Own.
QColor iconColor(IconColor color);

} // namespace chrono_text
