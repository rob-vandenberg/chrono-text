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

#include "documents/encoding_detection.h"
#include "documents/file_identity.h"

#include <QString>

#include <atomic>

// --- Version ------------------------------------------------------------
// text_file.h 0.2.74

// --- Version history ----------------------------------------------------
// v0.2.74: Replace in Files
// v0.2.73: Initial release

namespace chrono_text {

// A file read to be searched, or to be changed, without showing it.
struct TextFile {
    enum class State {
        Text,
        Skipped,  // it isn't text, it may not be read, or it is too large
        Gone,     // deleted meanwhile
        Unwanted,
    };
    State state = State::Skipped;
    DecodedFile content;
    QByteArray bytes;       // as they are on disk
    FileIdentity identity;  // from before they were read
};

// The encoding is recognized as at opening. A file with a null character in its first part is no text, unless it is UTF-16.
TextFile readTextFile(const QString &path, const DecodeRules &rules, const std::atomic_bool &isUnwanted);

} // namespace chrono_text
