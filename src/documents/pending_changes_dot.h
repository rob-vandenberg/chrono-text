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
#include <QWidget>

// --- Version ------------------------------------------------------------
// pending_changes_dot.h 0.2.82

// --- Version history ----------------------------------------------------
// v0.2.82: A ring around it on a tab with a color
// v0.1.67: Initial release

namespace chrono_text {

// The round dot left of the title of a tab with changes that are not saved yet. A widget, so that the color over the tabs that are not current does
// not lie over it: it looks the same on every tab, in light and dark.
class PendingChangesDot : public QWidget
{
    Q_OBJECT

public:
    explicit PendingChangesDot(QWidget *parent = nullptr);
    static QColor color();
    void draw(QPainter &painter, const QRect &place) const;
    // Around the dot, so that it can be seen on every color of a tab; an invalid color is no ring.
    void setRing(const QColor &color);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QColor m_ring;
};

} // namespace chrono_text
