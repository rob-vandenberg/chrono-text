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

#include "printing/print_settings.h"

#include <QColor>
#include <QTextCharFormat>

#include <vector>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// print_styles.h 0.2.91

// --- Version history ----------------------------------------------------
// v0.2.91: Initial release

namespace chrono_text {

// The styles of a text area as they come on paper: their fonts at their own size, without the zoom of the screen, and their colors
// as the settings want them.
class PrintStyles
{
public:
    // `resolution`: the dots per inch of the printer.
    PrintStyles(ScintillaEditBase *area, PrintSettings::Colors colors, int resolution);

    const QTextCharFormat &format(int style) const { return m_formats[static_cast<std::size_t>(style)]; }
    // Behind the whole text; white needs no painting.
    const QColor &paper() const { return m_paper; }
    // 'U', 'L' or 'C' for a style that shows its letters so; else 0.
    char caseOf(int style) const { return m_cases[static_cast<std::size_t>(style)]; }

private:
    std::vector<QTextCharFormat> m_formats;
    std::vector<char> m_cases;
    QColor m_paper;
};

// A color that can be read on white, made darker as far as needed.
QColor readableOnWhite(QColor color);

} // namespace chrono_text
