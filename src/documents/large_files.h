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

#include <QtGlobal>

#include <optional>

// --- Version ------------------------------------------------------------
// large_files.h 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v0.2.92: Initial release

namespace chrono_text {

class Document;
struct FileSettings;

// What a large file does without, so that it opens fast and typing in it stays fast (Preferences › Files › Large files). It never has language
// colors and folding; these are off unless the user left them on.
struct LargeFileLimits {
    bool hasMatching = false;  // brackets and tags
    bool hasCompletion = false;
    bool hasSameWord = false;
    bool hasLinks = false;

    bool operator==(const LargeFileLimits &) const = default;
};

namespace large_files {

// From this size on a file is asked about before it is opened.
constexpr qint64 huge = Q_INT64_C(1) << 31;
// A text from this size on needs a text area that can hold more than 2 GB; there has to be room to type.
constexpr qint64 forLargeText = Q_INT64_C(1'900'000'000);

// Those of a file of this size; none when it isn't large, or the limits are off.
std::optional<LargeFileLimits> limitsFor(qint64 size, const FileSettings &settings);
// Gives a tab whose file is opened its limits, and turns its word wrap off where the settings say so.
void limit(Document *document, qint64 size, const FileSettings &settings);
// What opening a file takes: its bytes and its text are both there for a moment.
qint64 memoryNeeded(qint64 size);
// Whether the computer has that much memory free. One that doesn't tell has it.
bool fitsInMemory(qint64 size);

} // namespace large_files

} // namespace chrono_text
