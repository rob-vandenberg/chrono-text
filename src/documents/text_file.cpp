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

#include "documents/text_file.h"

#include "documents/encodings.h"

#include <QFile>

#include <limits>
#include <new>

// --- Version ------------------------------------------------------------
// text_file.cpp 0.2.74

// --- Version history ----------------------------------------------------
// v0.2.74: Replace in Files
// v0.2.73: Initial release

namespace chrono_text {

TextFile readTextFile(const QString &path, const DecodeRules &rules, const std::atomic_bool &isUnwanted)
{
    constexpr qint64 firstPart = 1 << 16;
    constexpr qint64 pieceSize = 1 << 22;
    constexpr qint64 largest = std::numeric_limits<int>::max();  // a text area holds no more
    TextFile read;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        read.state = file.exists() ? TextFile::State::Skipped : TextFile::State::Gone;
        return read;
    }
    read.identity = FileIdentity::of(file).value_or(FileIdentity());
    try {
        QByteArray bytes = file.read(firstPart);
        const auto isUtf16 = [](const QString &encoding) { return encoding.startsWith(QLatin1String("UTF-16")); };
        if (file.size() >= largest || (bytes.contains('\0') && !isUtf16(detectEncoding(bytes, rules))))
            return read;
        bytes.reserve(file.size());
        while (!file.atEnd() && file.error() == QFileDevice::NoError && bytes.size() < largest) {
            if (isUnwanted) {
                read.state = TextFile::State::Unwanted;
                return read;
            }
            const QByteArray piece = file.read(pieceSize);
            if (piece.isEmpty())
                break;
            bytes += piece;
        }
        if (file.error() != QFileDevice::NoError || bytes.size() >= largest)
            return read;
        read.content = decodeFile(bytes, rules);
        read.bytes = std::move(bytes);
        read.state = read.content.text.size() < largest ? TextFile::State::Text : TextFile::State::Skipped;
    } catch (const std::bad_alloc &) {
        read = {};  // too large for this computer
    }
    return read;
}

} // namespace chrono_text
