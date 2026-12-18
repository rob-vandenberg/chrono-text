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

#include "chrono/look/program_scale.h"
#include "chrono_library.h"

#include <QLabel>

#include <algorithm>

// --- Version ------------------------------------------------------------
// field_label.h 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.98: Initial release

namespace chrono_text {

// The label before a field. It is as wide as the widest label of its group, so that the fields start at the same place,
// and puts its words on more lines before the page gets too wide.
class FieldLabel : public QLabel
{
public:
    FieldLabel() { setWordWrap(true); }

    void setColumnWidth(int width)
    {
        if (width == m_columnWidth)
            return;
        m_columnWidth = width;
        updateGeometry();
    }

    QSize sizeHint() const override
    {
        const int width = std::max(m_columnWidth, wordsWidth());
        return {width, heightForWidth(width)};
    }

    QSize minimumSizeHint() const override
    {
        constexpr int narrowest = 140;  // at 100%
        const int width = std::min(sizeHint().width(), scaledSize(narrowest));
        return {width, fontMetrics().height()};
    }

    // Its words on one line.
    int wordsWidth() const
    {
        constexpr int measured = 2;  // a label can ask a little more than its text measures
        return fontMetrics().horizontalAdvance(text()) + measured;
    }

private:
    int m_columnWidth = 0;
};

} // namespace chrono_text
