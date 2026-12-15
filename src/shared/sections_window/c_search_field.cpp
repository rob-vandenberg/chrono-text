// SPDX-License-Identifier: AGPL-3.0-only
//
// CSearchField, the search field of the windows with sections of every Chrono program.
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

#include "shared/sections_window/c_search_field.h"

#include "shared/sections_window/c_window_look.h"

#include <QEvent>
#include <QIcon>
#include <QKeyEvent>
#include <QPainter>
#include <QStyle>
#include <QStyleOptionFrame>

// --- Version ------------------------------------------------------------
// c_search_field.cpp 0.0.34

// --- Version history ----------------------------------------------------
// v0.0.34: Initial release

namespace {

constexpr int iconSide = 16;
constexpr int beforeIcon = 4;  // after the place of the caret
constexpr int iconToWords = 6;

} // namespace

CSearchField::CSearchField(QWidget *parent)
    : QLineEdit(parent)
{
    setAccessibleName(tr("Search"));
}

void CSearchField::keyPressEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_Escape:
        if (text().isEmpty())
            event->ignore();
        else
            clear();
        return;
    case Qt::Key_Up:
    case Qt::Key_PageUp:
        emit stepAsked(-1);
        return;
    case Qt::Key_Down:
    case Qt::Key_PageDown:
        emit stepAsked(1);
        return;
    default:
        QLineEdit::keyPressEvent(event);
    }
}

void CSearchField::paintEvent(QPaintEvent *event)
{
    QLineEdit::paintEvent(event);
    if (!text().isEmpty())
        return;
    QStyleOptionFrame option;
    initStyleOption(&option);
    const QRect inside = style()->subElementRect(QStyle::SE_LineEditContents, &option, this);
    const int side = CWindowLook::scaledSize(iconSide);
    QRect icon(inside.left() + CWindowLook::scaledSize(beforeIcon), 0, side, side);
    icon.moveTop(inside.top() + (inside.height() - side) / 2);
    QPainter painter(this);
    CWindowLook::icon(QStringLiteral("search")).paint(&painter, icon);
    painter.setPen(palette().color(QPalette::PlaceholderText));
    painter.drawText(inside.adjusted(icon.right() + 1 + CWindowLook::scaledSize(iconToWords) - inside.left(), 0, 0, 0),
                     Qt::AlignLeft | Qt::AlignVCenter, tr("Search..."));
}

void CSearchField::changeEvent(QEvent *event)
{
    QLineEdit::changeEvent(event);
    if (event->type() == QEvent::LanguageChange) {
        setAccessibleName(tr("Search"));
        update();
    }
}
