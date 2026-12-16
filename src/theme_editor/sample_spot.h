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

#include <QRect>
#include <QString>

#include <vector>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// sample_spot.h 0.2.100

// --- Version history ----------------------------------------------------
// v0.2.100: Initial release

namespace chrono_text {

// A place in the sample with a look of its own besides that of the text: a sign, a margin, a frame around words.
struct SampleSpot {
    QString part;  // of the theme, for all languages
    QRect place;   // in the text area
    int position = 0;  // in the text, for the order of the parts; negative in the margins
    int beside = 0;    // pixels at both sides that belong to the frame only
};

// Where things are in the text area of a sample.
namespace sample_place {

int lineHeight(const ScintillaEditBase *area);
int lines(const ScintillaEditBase *area);
bool isShown(const ScintillaEditBase *area, int line);
int lineOf(const ScintillaEditBase *area, int position);
int lineStart(const ScintillaEditBase *area, int line);
int lineEnd(const ScintillaEditBase *area, int line);
int top(const ScintillaEditBase *area, int position);
int across(const ScintillaEditBase *area, int position);
int leftOfText(const ScintillaEditBase *area);
// The width of a column.
double columnWidth(const ScintillaEditBase *area);
constexpr int besideWords = 2;  // between the words and their frame
// Around these words, with that room beside them; more than one when they go on on the next line.
std::vector<QRect> around(const ScintillaEditBase *area, int start, int end);

} // namespace sample_place

} // namespace chrono_text
