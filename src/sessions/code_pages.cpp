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

#include "sessions/code_pages.h"

#include "documents/encodings.h"

#include <QRegularExpression>

#include <map>

// --- Version ------------------------------------------------------------
// code_pages.cpp 0.2.90

// --- Version history ----------------------------------------------------
// v0.2.90: Initial release

namespace chrono_text {

namespace code_pages {

namespace {

// Those whose number is not in their name.
const std::map<QString, int> &others()
{
    static const std::map<QString, int> all{
        {QStringLiteral("KOI8-R"), 20866}, {QStringLiteral("KOI8-U"), 21866}, {QStringLiteral("Macintosh"), 10007},
        {QStringLiteral("Big5 (Traditional)"), 950}, {QStringLiteral("GB2312 (Simplified)"), 936}, {QStringLiteral("Shift-JIS"), 932},
        {QStringLiteral("Windows 949"), 949}, {QStringLiteral("EUC-KR"), 51949}, {QStringLiteral("TIS-620"), 874},
    };
    return all;
}

} // namespace

int numberOf(const QString &encoding)
{
    if (!encodings::isCharacterSet(encoding))
        return none;
    if (const auto found = others().find(encoding); found != others().end())
        return found->second;
    // "ISO 8859-6", "Windows-1256", "OEM 720", "OEM-US : CP437".
    static const QRegularExpression iso(QStringLiteral("^ISO 8859-(\\d+)$"));
    static const QRegularExpression other(QStringLiteral("(\\d{3,4})"));
    constexpr int firstIso = 28590;
    if (const QRegularExpressionMatch match = iso.match(encoding); match.hasMatch())
        return firstIso + match.captured(1).toInt();
    const QRegularExpressionMatch match = other.match(encoding);
    return match.hasMatch() ? match.captured(1).toInt() : none;
}

QString encodingOf(int number)
{
    if (number <= 0)
        return {};
    for (const QString &each : encodings::characterSets()) {
        if (numberOf(each) == number)
            return each;
    }
    return {};
}

} // namespace code_pages

} // namespace chrono_text
