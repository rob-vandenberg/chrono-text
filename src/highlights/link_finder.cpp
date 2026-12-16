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

#include "highlights/link_finder.h"

#include <QStringList>

#include <algorithm>

// --- Version ------------------------------------------------------------
// link_finder.cpp 0.2.71

// --- Version history ----------------------------------------------------
// v0.2.71: Initial release

namespace chrono_text {

namespace link_finder {

namespace {

using text_search::Position;
using text_search::Range;

bool isLetterOrDigit(char letter)
{
    return (letter >= 'a' && letter <= 'z') || (letter >= 'A' && letter <= 'Z') || (letter >= '0' && letter <= '9') || letter == '_';
}

// Whether an address goes on with this one.
bool belongs(QChar letter)
{
    constexpr char16_t unreadable = 0xFFFD;
    if (letter.isSpace() || letter.category() == QChar::Other_Control || letter.unicode() == unreadable)
        return false;
    if (letter.unicode() < 0x80)
        return !QStringView(u"\"<>`{}|\\^").contains(letter);
    switch (letter.category()) {
    case QChar::Punctuation_Open:
    case QChar::Punctuation_Close:
    case QChar::Punctuation_InitialQuote:
    case QChar::Punctuation_FinalQuote:
    case QChar::Punctuation_Other:
        return false;
    default:
        return true;
    }
}

// The length without the signs that belong to the sentence around it.
qsizetype withoutSentence(const QString &address, qsizetype length)
{
    while (length > 0) {
        const QChar last = address[length - 1];
        if (QStringView(u".,;:!?'").contains(last)) {
            --length;
            continue;
        }
        const QChar open = last == u')' ? u'(' : last == u']' ? u'[' : QChar();
        const QStringView kept = QStringView(address).first(length);
        if (open.isNull() || kept.count(open) >= kept.count(last))
            break;
        --length;
    }
    return length;
}

} // namespace

std::vector<QByteArray> startsWith(const QString &extraTypes)
{
    std::vector<QByteArray> starts{"http://", "https://", "ftp://", "file:/", "mailto:"};
    for (const QString &type : extraTypes.split(u' ', Qt::SkipEmptyParts)) {
        const QByteArray start = (type.contains(u':') ? type : type + u':').toUtf8().toLower();
        if (!start.startsWith(':'))
            starts.push_back(start);
    }
    return starts;
}

std::vector<Range> in(std::string_view text, const std::vector<QByteArray> &starts)
{
    std::vector<Range> found;
    std::size_t searched = 0;
    for (std::size_t colon = text.find(':'); colon != std::string_view::npos; colon = text.find(':', std::max(colon + 1, searched))) {
        for (const QByteArray &start : starts) {
            const auto before = static_cast<std::size_t>(start.indexOf(':'));
            const auto size = static_cast<std::size_t>(start.size());
            if (colon < searched + before)
                continue;
            const std::size_t first = colon - before;
            if (text.size() <= first + size || QByteArray(text.data() + first, start.size()).toLower() != start
                || (first > 0 && isLetterOrDigit(text[first - 1])))
                continue;
            std::size_t last = first + size;
            while (last < text.size() && (static_cast<unsigned char>(text[last]) >= 0x80 || belongs(QLatin1Char(text[last]))))
                ++last;
            const QString address = QString::fromUtf8(text.data() + first + size, static_cast<qsizetype>(last - first - size));
            qsizetype length = std::find_if_not(address.begin(), address.end(), belongs) - address.begin();
            if (first > 0 && text[first - 1] == '\'')
                length = std::min(length, address.indexOf(u'\'') < 0 ? length : address.indexOf(u'\''));
            length = withoutSentence(address, length);
            if (QStringView(address).first(length).count(u'/') == length)
                continue;  // nothing, or only "//"
            searched = first + size + static_cast<std::size_t>(address.first(length).toUtf8().size());
            found.push_back({static_cast<Position>(first), static_cast<Position>(searched)});
            break;
        }
    }
    return found;
}

} // namespace link_finder

} // namespace chrono_text
