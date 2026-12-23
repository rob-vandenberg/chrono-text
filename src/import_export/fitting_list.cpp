// SPDX-License-Identifier: AGPL-3.0-only
//
// A list in a window that is as high as what is in it, and scrolls once that is more than a certain height.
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

#include "import_export/fitting_list.h"

#include "chrono/look/program_scale.h"
#include "chrono_library.h"

#include <QEvent>
#include <QScrollBar>

#include <algorithm>

// --- Version ------------------------------------------------------------
// fitting_list.cpp 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: Initial release

namespace chrono_text {

FittingList::FittingList(QWidget *contents, int leastWidth, int mostHeight, QWidget *parent)
    : QScrollArea(parent)
    , m_leastWidth(leastWidth)
    , m_mostHeight(mostHeight)
{
    setFrameShape(QFrame::NoFrame);
    setWidgetResizable(true);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setWidget(contents);
    QSizePolicy policy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    policy.setHeightForWidth(true);
    setSizePolicy(policy);
}

int FittingList::wholeHeight(int width) const
{
    return widget()->hasHeightForWidth() ? widget()->heightForWidth(width) : widget()->sizeHint().height();
}

int FittingList::heightForWidth(int width) const
{
    return std::min(wholeHeight(width), scaledSize(m_mostHeight));
}

QSize FittingList::minimumSizeHint() const
{
    // With room for the scroll bar: whether it is needed depends on the width.
    const int width = std::max(widget()->minimumSizeHint().width() + verticalScrollBar()->sizeHint().width(), scaledSize(m_leastWidth));
    return {width, heightForWidth(width)};
}

QSize FittingList::sizeHint() const
{
    return minimumSizeHint();
}

bool FittingList::event(QEvent *event)
{
    const bool isDone = QScrollArea::event(event);
    // In a window that is higher than needed, what stands below the list stays right below it. Not in resizeEvent: Qt calls that while it is
    // still placing the part inside the list.
    if (event->type() == QEvent::Resize) {
        const int whole = wholeHeight(width());
        setMaximumHeight(whole <= scaledSize(m_mostHeight) ? whole : wholeHeight(width() - verticalScrollBar()->sizeHint().width()));
    }
    return isDone;
}

} // namespace chrono_text
