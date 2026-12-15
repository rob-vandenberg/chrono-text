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

#pragma once

#include <QLineEdit>

// --- Version ------------------------------------------------------------
// c_search_field.h 0.0.34

// --- Version history ----------------------------------------------------
// v0.0.34: Initial release

// A field without a label: while it is empty it shows a magnifying glass and "Search..." in grey. Esc empties it; in an
// empty field Esc is left to the window, as Up, Down, PgUp and PgDn always are.
class CSearchField : public QLineEdit
{
    Q_OBJECT

public:
    explicit CSearchField(QWidget *parent = nullptr);

signals:
    // Up, Down, PgUp or PgDn: -1 to the previous section, 1 to the next.
    void stepAsked(int step);

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void changeEvent(QEvent *event) override;
};
