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

#include <QSplitter>

// --- Version ------------------------------------------------------------
// area_splitter.h 0.2.83

// --- Version history ----------------------------------------------------
// v0.2.83: Initial release

namespace chrono_text {

// The line between the two areas of tabs: it can be dragged, a double click makes both areas equal, a right click offers to turn them.
class AreaSplitter : public QSplitter
{
    Q_OBJECT

public:
    explicit AreaSplitter(QWidget *parent);

    // The part of the room that one of the two has.
    double shareOf(QWidget *area) const;
    void setShareOf(QWidget *area, double share);

signals:
    void equalAsked();
    // A quarter to the right, or -1 to the left.
    void turnAsked(int quarters);

protected:
    QSplitterHandle *createHandle() override;
};

} // namespace chrono_text
