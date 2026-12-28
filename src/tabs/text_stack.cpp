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

#include "tabs/text_stack.h"

// --- Version ------------------------------------------------------------
// text_stack.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

TextStack::TextStack(QWidget *parent)
    : QStackedWidget(parent)
{
}

void TextStack::setBorder(int pixels)
{
    m_border = pixels;
    take();
}

void TextStack::setRoomAbove(int pixels)
{
    if (m_above == pixels)
        return;
    m_above = pixels;
    take();
}

QRect TextStack::inside() const
{
    return rect().adjusted(m_border, m_border, -m_border, -m_border);
}

void TextStack::take()
{
    setContentsMargins(m_border, m_border + m_above, m_border, m_border);
}

} // namespace chrono_text
