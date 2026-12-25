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

#include "search/text_search.h"

#include <QColor>
#include <QString>

#include <vector>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// mark_look.h 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Initial release

namespace chrono_text {

struct TextTheme;

// How the theme shows words that are lit up, such as a match: with a background, a frame, or both. A color that isn't valid isn't there.
struct MarkLook {
    QColor background;
    QColor border;

    static MarkLook of(const TextTheme &theme, const QString &part);
};

namespace mark_look {

// A frame has a color of its own, so it needs an indicator of its own beside that of the background.
int frameOf(int indicator);
// Gives the indicator and its frame this look.
void dress(ScintillaEditBase *area, int indicator, const MarkLook &look);
void hide(ScintillaEditBase *area, int indicator);
// The look of the frame alone.
void dressFrame(ScintillaEditBase *area, int frame, const QColor &color);
void clear(ScintillaEditBase *area, int indicator);
// Lights these up; two that touch have a frame each.
void fill(ScintillaEditBase *area, int indicator, const std::vector<text_search::Range> &ranges);

} // namespace mark_look

} // namespace chrono_text
