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

#include "documents/line_numbers.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <algorithm>

// --- Version ------------------------------------------------------------
// line_numbers.cpp 0.0.40

// --- Version history ----------------------------------------------------
// v0.0.40: Initial release

namespace chrono_text {

namespace {

constexpr Scintilla::uptr_t numberMargin = 0;
constexpr int roomBeside = 8;  // pixels
constexpr int fewestDigitsOnScreen = 3;
constexpr int fewestDigitsOfFile = 4;

int digitsOf(Scintilla::sptr_t number)
{
    int digits = 1;
    for (; number >= 10; number /= 10)
        ++digits;
    return digits;
}

} // namespace

LineNumbers *LineNumbers::of(ScintillaEditBase *area)
{
    auto *numbers = area->findChild<LineNumbers *>(Qt::FindDirectChildrenOnly);
    return numbers != nullptr ? numbers : new LineNumbers(area);
}

LineNumbers::LineNumbers(ScintillaEditBase *area)
    : QObject(area)
    , m_area(area)
{
    m_area->send(SCI_SETMARGINTYPEN, numberMargin, SC_MARGIN_NUMBER);
    connect(m_area, &ScintillaEditBase::updateUi, this, &LineNumbers::fit);
    connect(m_area, &ScintillaEditBase::verticalScrolled, this, &LineNumbers::fit);
    connect(m_area, &ScintillaEditBase::linesAdded, this, &LineNumbers::fit);
    connect(m_area, &ScintillaEditBase::zoom, this, &LineNumbers::fit);
    connect(m_area, &ScintillaEditBase::resized, this, &LineNumbers::fit);
}

void LineNumbers::show(bool isShown, bool hasConstantWidth)
{
    m_isShown = isShown;
    m_hasConstantWidth = hasConstantWidth;
    fit();
}

void LineNumbers::fit()
{
    int width = 0;
    if (m_isShown) {
        const auto lines = m_area->send(SCI_GETLINECOUNT);
        auto largest = lines;
        if (!m_hasConstantWidth) {
            const auto below = m_area->send(SCI_GETFIRSTVISIBLELINE) + m_area->send(SCI_LINESONSCREEN);
            largest = std::min(lines, m_area->send(SCI_DOCLINEFROMVISIBLE, static_cast<Scintilla::uptr_t>(below)) + 1);
        }
        const int digits = std::max(digitsOf(largest), m_hasConstantWidth ? fewestDigitsOfFile : fewestDigitsOnScreen);
        const auto digit = m_area->send(SCI_TEXTWIDTH, STYLE_LINENUMBER, reinterpret_cast<Scintilla::sptr_t>("8"));
        width = digits * static_cast<int>(digit) + roomBeside;
    }
    if (m_area->send(SCI_GETMARGINWIDTHN, numberMargin) != width)
        m_area->send(SCI_SETMARGINWIDTHN, numberMargin, width);
}

} // namespace chrono_text
