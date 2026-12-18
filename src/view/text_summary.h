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

#include <QString>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// text_summary.h 1.0.139

// --- Version history ----------------------------------------------------
// v1.0.139: Localization is called Regional Formats
// v1.0.133: Uses the Chrono C++ library
// v0.2.81: Initial release

namespace chrono_text {

class Document;

struct TextSummary {
    qint64 characters = 0;  // without line endings
    qint64 words = 0;       // between white space
    qint64 lines = 0;
    qint64 bytes = 0;
    qint64 selectedCharacters = 0;
    qint64 selectedBytes = 0;
    int selectedRanges = 0;
};

TextSummary summaryOf(const ScintillaEditBase *area);

// What View › Summary... shows, one line for each number.
QString summaryText(const Document &document, const CRegionalFormats &regionalFormats);

} // namespace chrono_text
