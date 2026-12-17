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
#include <QObject>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// margin_marks.h 0.2.114

// --- Version history ----------------------------------------------------
// v0.2.114: Higher lines
// v0.2.80: The marks of hidden lines
// v0.2.70: Initial release

namespace chrono_text {

struct MarginsLook;
struct TextTheme;

// The two margins between the line numbers and the text of one text area: that of the bookmarks, where a click sets or
// clears one, and the thin one of the changed lines. Their sizes follow the zoom and the font.
class MarginMarks : public QObject
{
    Q_OBJECT

public:
    // The one of this text area, made at the first use; it lives as long as the text area.
    static MarginMarks *of(ScintillaEditBase *area);

    // After the theme, whose colours it uses.
    void show(const TextTheme &theme, const MarginsLook &look);

private:
    explicit MarginMarks(ScintillaEditBase *area);

    void fit();
    // Two small arrows, as high as a line of the text.
    void drawHiddenMarks(int width, int height);

    ScintillaEditBase *m_area;
    bool m_showsBookmarks = false;
    bool m_showsChanges = false;
    QColor m_hiddenColor;
};

} // namespace chrono_text
