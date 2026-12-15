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

#include <QObject>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// line_numbers.h 0.0.40

// --- Version history ----------------------------------------------------
// v0.0.40: Initial release

namespace chrono_text {

// The line number margin of one text area. Its width is that of the digits it needs plus a little room: either those of
// the largest line number on the screen, at least 3, or those of the file's last line number, at least 4.
class LineNumbers : public QObject
{
    Q_OBJECT

public:
    // The one of this text area, made at the first use; it lives as long as the text area.
    static LineNumbers *of(ScintillaEditBase *area);

    void show(bool isShown, bool hasConstantWidth);

private:
    explicit LineNumbers(ScintillaEditBase *area);

    void fit();

    ScintillaEditBase *m_area;
    bool m_isShown = false;
    bool m_hasConstantWidth = false;
};

} // namespace chrono_text
