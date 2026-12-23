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

#include "editor_themes/text_theme.h"

class QSettings;

// --- Version ------------------------------------------------------------
// all_styles.h 1.2.160

// --- Version history ----------------------------------------------------
// v1.2.160: Files with clear names and places
// v0.1.58: Initial release

namespace chrono_text {

// One value for all styles: which values of the theme's style "Global override" replace those of every style.
struct AllStyles {
    bool hasForeground = false;
    bool hasBackground = false;
    bool hasFont = false;
    bool hasSize = false;
    bool isBold = false;
    bool isItalic = false;
    bool isUnderlined = false;

    bool operator==(const AllStyles &) const = default;
};

namespace all_styles {

inline const QString overrideName = QStringLiteral("Global override");

AllStyles kept(const QSettings *settings);
void keep(QSettings &settings, const AllStyles &styles);
// The theme with those values in the Default Style and in every style of a language; the other global styles look as before.
TextTheme applied(TextTheme theme, const AllStyles &styles);

} // namespace all_styles

} // namespace chrono_text
