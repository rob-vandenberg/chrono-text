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


#include "documents/character_conversion.h"

#include <QString>

#include <iconv.h>

#include <array>
#include <cerrno>

// --- Version ------------------------------------------------------------
// character_conversion.cpp 1.2.172

// --- Version history ----------------------------------------------------
// v1.2.172: Initial release: out of encodings.cpp

namespace chrono_text::encodings {

namespace {

QByteArray keptByte(unsigned char byte)
{
    return QString(QChar(static_cast<char16_t>(keptByteBase + byte))).toUtf8();
}

} // namespace

QByteArray convert(const QByteArray &input, const char *from, const char *to)
{
    iconv_t converter = iconv_open(to, from);
    if (converter == reinterpret_cast<iconv_t>(-1))
        return input;
    const bool fromUtf8Text = qstrcmp(from, "UTF-8") == 0;
    QByteArray output;
    output.reserve(input.size() * 2);
    char *in = const_cast<char *>(input.constData());
    std::size_t inLeft = static_cast<std::size_t>(input.size());
    std::array<char, 4096> buffer{};
    // Some sets (Windows-1258) hold a letter back until they know that no accent follows.
    const auto takeHeldBack = [&] {
        char *out = buffer.data();
        std::size_t outLeft = buffer.size();
        iconv(converter, nullptr, nullptr, &out, &outLeft);
        output.append(buffer.data(), static_cast<qsizetype>(buffer.size() - outLeft));
    };
    while (inLeft > 0) {
        char *out = buffer.data();
        std::size_t outLeft = buffer.size();
        const std::size_t result = iconv(converter, &in, &inLeft, &out, &outLeft);
        output.append(buffer.data(), static_cast<qsizetype>(buffer.size() - outLeft));
        if (result != static_cast<std::size_t>(-1) || errno == E2BIG)
            continue;
        // EILSEQ or EINVAL: a sequence that cannot be converted.
        takeHeldBack();
        if (!fromUtf8Text) {
            output.append(keptByte(static_cast<unsigned char>(*in)));
            ++in;
            --inLeft;
            continue;
        }
        const auto lead = static_cast<unsigned char>(*in);
        std::size_t length = lead >= 0xF0 ? 4 : lead >= 0xE0 ? 3 : lead >= 0xC0 ? 2 : 1;
        length = qMin(length, inLeft);
        const QString character = QString::fromUtf8(in, static_cast<qsizetype>(length));
        const char32_t code = character.isEmpty() ? 0 : character.at(0).unicode();
        if (character.size() == 1 && code >= keptByteBase && code <= keptByteBase + 0xFF)
            output.append(static_cast<char>(code - keptByteBase));
        else
            output.append('?');  // all the sets here are ASCII-based
        in += length;
        inLeft -= length;
    }
    takeHeldBack();
    iconv_close(converter);
    return output;
}

} // namespace chrono_text::encodings
