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

#include <QWidget>

class QCheckBox;
class QLabel;

// --- Version ------------------------------------------------------------
// part_tick.h 0.2.97

// --- Version history ----------------------------------------------------
// v0.2.97: Initial release

namespace chrono_text {

// A tick box in the windows Export and Import, with a smaller, gray sentence below its text.
class PartTick : public QWidget
{
public:
    PartTick(const QString &name, const QString &note, QWidget *parent = nullptr);

    QCheckBox *box() const { return m_box; }
    QLabel *note() const { return m_note; }

private:
    QCheckBox *m_box;
    QLabel *m_note;
};

} // namespace chrono_text
