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
#include <QIcon>
#include <QString>

// --- Version ------------------------------------------------------------
// toolbar_icon.h 0.2.99

// --- Version history ----------------------------------------------------
// v0.2.99: An icon for a background of its own
// v0.0.6: Copied from Chrono IP Scanner 0.0.3

namespace chrono_text {

// The size the icons are drawn for in art/icons-*/, in pixels at 100% (Chrono Rename's D-027): shown at exactly this size they need
// no scaling and every line falls on whole pixels.
inline constexpr int iconPixels = 24;

// One of the program's own icons, in the colors of the theme in use: art/icons-light or art/icons-dark.
QIcon toolbarIcon(const QString& name);
// The one for this background, light or dark, and in a chosen line the one for that.
QIcon toolbarIconOn(const QColor& background, const QString& name, const QColor& chosen = {});

} // namespace chrono_text
