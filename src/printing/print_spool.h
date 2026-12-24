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

#include <QStringList>

class QPainter;
class QPrinter;

// --- Version ------------------------------------------------------------
// print_spool.h 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: A cancelled print on Windows; a file name that is not given is a cancel
// v0.2.91: Initial release

namespace chrono_text {

// The file in which the pages for a printer are collected. Qt sends them when the painting ends, also after a Cancel, and has no way
// to stop that: its abort() does nothing. Broken off here, nothing is sent.
class PrintSpool
{
public:
    // Begins the painting; false when that isn't possible, or when the user closed the window in which a printer of Windows asks a file name.
    bool begin(QPainter &painter, QPrinter &printer);
    bool isCancelled() const { return m_isCancelled; }
    // Call it before the painter ends.
    void breakOff(const QPrinter &printer) const;

private:
    QStringList m_files;  // those open before; then those of the printer
    bool m_isCancelled = false;
};

} // namespace chrono_text
