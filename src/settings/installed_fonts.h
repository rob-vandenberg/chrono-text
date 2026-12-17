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
#include <QStringList>

// --- Version ------------------------------------------------------------
// installed_fonts.h 0.2.114

// --- Version history ----------------------------------------------------
// v0.2.114: Initial release

namespace chrono_text {

// The fonts on this computer, with those of the program. Qt reads them once, at the first use; here they can be read again.
class InstalledFonts : public QObject
{
    Q_OBJECT

public:
    static InstalledFonts &instance();

    const QStringList &families();
    // Looks whether fonts were installed or removed since the last time.
    void readAgain();

signals:
    // The fonts were read again: a font that was missing can be there now.
    void changed();

private:
    InstalledFonts() = default;

    QStringList m_families;
};

} // namespace chrono_text
