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

#include "tabs/area_splitter.h"

#include <QCoreApplication>
#include <QContextMenuEvent>
#include <QMenu>

#include <cmath>

// --- Version ------------------------------------------------------------
// area_splitter.cpp 0.2.83

// --- Version history ----------------------------------------------------
// v0.2.83: Initial release

namespace chrono_text {

namespace {

class Line : public QSplitterHandle
{
public:
    Line(Qt::Orientation orientation, AreaSplitter *splitter)
        : QSplitterHandle(orientation, splitter)
        , m_splitter(splitter)
    {
    }

protected:
    void mouseDoubleClickEvent(QMouseEvent *) override { emit m_splitter->equalAsked(); }

    void contextMenuEvent(QContextMenuEvent *event) override
    {
        auto *menu = new QMenu(this);
        menu->setAttribute(Qt::WA_DeleteOnClose);
        menu->setObjectName(QStringLiteral("area-menu"));
        connect(menu->addAction(QCoreApplication::translate("AreaSplitter", "Rotate to &Right")), &QAction::triggered, m_splitter, [splitter = m_splitter] { emit splitter->turnAsked(1); });
        connect(menu->addAction(QCoreApplication::translate("AreaSplitter", "Rotate to &Left")), &QAction::triggered, m_splitter, [splitter = m_splitter] { emit splitter->turnAsked(-1); });
        menu->popup(event->globalPos());
    }

private:
    AreaSplitter *m_splitter;
};

} // namespace

AreaSplitter::AreaSplitter(QWidget *parent)
    : QSplitter(parent)
{
}

QSplitterHandle *AreaSplitter::createHandle()
{
    return new Line(orientation(), this);
}

double AreaSplitter::shareOf(QWidget *area) const
{
    const QList<int> all = sizes();
    const int both = all.value(0) + all.value(1);
    return both == 0 ? 0 : static_cast<double>(all.value(indexOf(area))) / both;
}

void AreaSplitter::setShareOf(QWidget *area, double share)
{
    const int both = (orientation() == Qt::Horizontal ? width() : height()) - handleWidth();
    const int size = static_cast<int>(std::lround(both * share));
    setSizes(indexOf(area) == 0 ? QList<int>{size, both - size} : QList<int>{both - size, size});
}

} // namespace chrono_text
