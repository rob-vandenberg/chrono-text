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

#include <QApplication>

// --- Version ------------------------------------------------------------
// wait_cursor.h 0.1.49

// --- Version history ----------------------------------------------------
// v0.1.49: Initial release

namespace chrono_text {

// The cursor that tells to wait, for as long as it lives. Work on a small text is done before anybody sees it.
class WaitCursor
{
public:
    explicit WaitCursor(bool isNeeded) : m_isNeeded(isNeeded)
    {
        if (m_isNeeded)
            QApplication::setOverrideCursor(Qt::WaitCursor);
    }
    ~WaitCursor()
    {
        if (m_isNeeded)
            QApplication::restoreOverrideCursor();
    }
    WaitCursor(const WaitCursor &) = delete;
    WaitCursor &operator=(const WaitCursor &) = delete;

private:
    bool m_isNeeded;
};

} // namespace chrono_text
