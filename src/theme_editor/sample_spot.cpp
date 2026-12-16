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

#include "theme_editor/sample_spot.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

// --- Version ------------------------------------------------------------
// sample_spot.cpp 0.2.100

// --- Version history ----------------------------------------------------
// v0.2.100: Initial release

namespace chrono_text {

namespace sample_place {

namespace {

int ask(const ScintillaEditBase *area, unsigned int message, int first = 0, int second = 0)
{
    return static_cast<int>(area->send(message, static_cast<Scintilla::uptr_t>(first), second));
}

} // namespace

int lineHeight(const ScintillaEditBase *area)
{
    return ask(area, SCI_TEXTHEIGHT);
}

int lines(const ScintillaEditBase *area)
{
    return ask(area, SCI_GETLINECOUNT);
}

bool isShown(const ScintillaEditBase *area, int line)
{
    return ask(area, SCI_GETLINEVISIBLE, line) != 0;
}

int lineOf(const ScintillaEditBase *area, int position)
{
    return ask(area, SCI_LINEFROMPOSITION, position);
}

int lineStart(const ScintillaEditBase *area, int line)
{
    return ask(area, SCI_POSITIONFROMLINE, line);
}

int lineEnd(const ScintillaEditBase *area, int line)
{
    return ask(area, SCI_GETLINEENDPOSITION, line);
}

int top(const ScintillaEditBase *area, int position)
{
    return ask(area, SCI_POINTYFROMPOSITION, 0, position);
}

int across(const ScintillaEditBase *area, int position)
{
    return ask(area, SCI_POINTXFROMPOSITION, 0, position);
}

int leftOfText(const ScintillaEditBase *area)
{
    int left = 0;
    for (int margin = 0; margin < ask(area, SCI_GETMARGINS); ++margin)
        left += ask(area, SCI_GETMARGINWIDTHN, margin);
    return left;
}

double columnWidth(const ScintillaEditBase *area)
{
    const QByteArray many(100, ' ');
    const auto width = area->send(SCI_TEXTWIDTH, STYLE_DEFAULT, reinterpret_cast<Scintilla::sptr_t>(many.constData()));
    return static_cast<double>(width) / static_cast<double>(many.size());
}

std::vector<QRect> around(const ScintillaEditBase *area, int start, int end)
{
    std::vector<QRect> places;
    const int height = lineHeight(area);
    const auto add = [&places, height](int left, int right, int y) { places.emplace_back(left - besideWords, y, right - left + 2 * besideWords, height); };
    int left = across(area, start);
    int y = top(area, start);
    int last = left;
    for (int at = start; at < end;) {
        const int next = ask(area, SCI_POSITIONAFTER, at);
        if (next <= at)
            break;
        if (const int nextY = top(area, next); nextY != y && next < end) {
            // The line is wrapped here.
            add(left, last + static_cast<int>(columnWidth(area)), y);
            left = across(area, next);
            y = nextY;
        } else if (nextY != y) {
            add(left, last + static_cast<int>(columnWidth(area)), y);
            return places;
        }
        last = across(area, next);
        at = next;
    }
    add(left, last, y);
    return places;
}

} // namespace sample_place

} // namespace chrono_text
