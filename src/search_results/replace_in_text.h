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

#include "documents/text_file.h"
#include "search/search_options.h"
#include "search/text_search.h"

#include <QByteArray>

#include <atomic>

// --- Version ------------------------------------------------------------
// replace_in_text.h 0.2.74

// --- Version history ----------------------------------------------------
// v0.2.74: Initial release

namespace chrono_text {

// The bytes of a file with every match replaced.
struct ReplacedText {
    enum class Problem {
        None,
        Encoding,   // it can't hold the new text
        Bytes,      // some don't belong to the encoding: the others could not be kept as they are
        TooLarge,
        TooLong,    // the regular expression takes too long
        Unwanted,
    };
    Problem problem = Problem::None;
    qint64 replaced = 0;
    QByteArray bytes;  // only when something was replaced
};

// Replaces as Replace All does. Every byte outside the replaced places is the one the file had, whatever its encoding was taken for, or there is
// a problem and no bytes.
ReplacedText replaceInText(const TextFile &file, const SearchOptions &options, const text_search::Query &query, const QByteArray &wordCharacters,
                           const std::atomic_bool &isUnwanted);

} // namespace chrono_text
