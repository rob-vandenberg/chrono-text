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

#include <QFrame>
#include <QPointer>
#include <QTimer>

#include <ScintillaEditBase.h>

// --- Version ------------------------------------------------------------
// map_preview.h 0.2.84

// --- Version history ----------------------------------------------------
// v0.2.84: Initial release

namespace chrono_text {

class DocumentTabs;
class TextStyler;

// The part of the text that the mouse points at in the map, in its normal size, beside the map. It has the text only while it shows.
class MapPreview : public QFrame
{
    Q_OBJECT

public:
    MapPreview(DocumentTabs *tabs, TextStyler *styler, QWidget *map);

    // `line` of the text of `area` comes in the middle; `y`: on the screen.
    void point(ScintillaEditBase *area, std::ptrdiff_t line, int y);
    void leave();

    ScintillaEditBase *text() const { return m_text; }

private:
    void showText();

    DocumentTabs *m_tabs;
    TextStyler *m_styler;
    QWidget *m_map;
    ScintillaEditBase *m_text;
    QPointer<ScintillaEditBase> m_area;
    std::ptrdiff_t m_line = 0;
    int m_y = 0;
    QTimer m_moment;
};

} // namespace chrono_text
