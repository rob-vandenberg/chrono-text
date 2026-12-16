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

#include <QObject>
// --- Version ------------------------------------------------------------
// play_guard.h 0.2.107

// --- Version history ----------------------------------------------------
// v0.2.107: Initial release

namespace chrono_text {

// While it exists, the keyboard and the mouse do nothing in the program, so nothing comes between the steps of a macro; Esc asks to stop. A question
// that a step asks, and the window of a search in files, can be used.
class PlayGuard : public QObject
{
    Q_OBJECT

public:
    PlayGuard();
    ~PlayGuard() override;

    bool isStopped() const { return m_isStopped; }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    bool m_isStopped = false;
};

} // namespace chrono_text
