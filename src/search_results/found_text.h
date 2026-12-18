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

#include "search_results/text_in_memory.h"

#include "chrono/regional_formats/c_regional_formats.h"

#include <QString>

#include <functional>

// --- Version ------------------------------------------------------------
// found_text.h 1.0.139

// --- Version history ----------------------------------------------------
// v1.0.139: Localization is called Regional Formats
// v1.0.133: Uses the Chrono C++ library
// v0.2.73: Find in Files; more of a long line
// v0.2.72: Initial release

namespace chrono_text {

// The styles of the list of results, as the themes number them.
namespace result_style {
constexpr char text = 0;
constexpr char search = 1;
constexpr char file = 2;
constexpr char line = 3;
constexpr char match = 4;
constexpr int currentLine = 6;
} // namespace result_style

// What was found in one text, ready to show: the lines of the list with their styles, and the places in the text.
struct FoundText {
    struct Row {
        int firstHit = 0;
        int hits = 0;
        int line = 0;    // of the text, from 1
        int prefix = 0;  // bytes before the line itself
        int length = 0;  // bytes, with the line ending of the list
    };
    QByteArray text;
    QByteArray styles;  // a byte for each of the text
    std::vector<Row> rows;
    std::vector<text_search::Position> places;  // the start and the end of every match by turns
    std::vector<int> shownAt;  // where in its row each match starts; -1: it is cut off
    bool isStopped = false;  // not everything was found: it was too much, or took too long
    bool tookTooLong = false;

    int hits() const { return static_cast<int>(shownAt.size()); }
};

// How the lines look.
struct ResultManner {
    QString lineLabel;  // "Line %1:"
    CRegionalFormats regionalFormats;
    bool hasOneHitPerRow = true;
    int mostHits = 1'000'000;
    qsizetype mostText = 200'000'000;  // bytes of the list: more would fill the memory of the computer
};

// Adds a row. `hits`: where the matches stand in `shown`, the text of the line or a part of it.
void addRow(FoundText &found, const ResultManner &manner, int line, const QByteArray &shown, const std::vector<text_search::Range> &hits);
// Searches the whole text, or these parts of it.
FoundText findIn(TextInMemory &text, const text_search::Query &query, const std::vector<text_search::Range> &ranges, const ResultManner &manner,
                 const std::atomic_bool *isUnwanted = nullptr);

} // namespace chrono_text
