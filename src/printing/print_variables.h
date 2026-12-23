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

#include "chrono/regional_formats/c_regional_formats.h"

#include <QDateTime>
#include <QString>

#include <array>

// --- Version ------------------------------------------------------------
// print_variables.h 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v1.0.139: Localization is called Regional Formats
// v1.0.133: Uses the Chrono C++ library
// v0.2.91: Initial release

namespace chrono_text {

// What the variables in a header or a footer stand for. The page is known only while the pages are made.
struct PrintVariables {
    QString path;  // of the file; the name of the tab when it has none
    QDateTime moment;
    CRegionalFormats regionalFormats;

    QString replacedIn(QString text, int page) const;
};

// In the order of the list in Preferences › Printing.
inline const std::array<QString, 7> printVariableNames{QStringLiteral("$(FULL_CURRENT_PATH)"), QStringLiteral("$(FILE_NAME)"), QStringLiteral("$(CURRENT_DIRECTORY)"),
                                                       QStringLiteral("$(CURRENT_PRINTING_PAGE)"), QStringLiteral("$(SHORT_DATE)"), QStringLiteral("$(LONG_DATE)"),
                                                       QStringLiteral("$(TIME)")};

} // namespace chrono_text
