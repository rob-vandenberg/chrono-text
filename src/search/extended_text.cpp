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

#include "search/extended_text.h"

#include <QHash>

#include <optional>

// --- Version ------------------------------------------------------------
// extended_text.cpp 0.1.45

// --- Version history ----------------------------------------------------
// v0.1.45: Initial release

namespace chrono_text {

namespace {

// A character written as a number: how many digits, in which base.
struct Number {
    qsizetype digits;
    int base;
};

const QHash<QChar, Number> &numbers()
{
    static const QHash<QChar, Number> all{{u'x', {2, 16}}, {u'd', {3, 10}}, {u'o', {3, 8}}, {u'b', {8, 2}}, {u'u', {4, 16}}};
    return all;
}

const QHash<QChar, QChar> &signs()
{
    static const QHash<QChar, QChar> all{{u'n', u'\n'}, {u'r', u'\r'}, {u't', u'\t'}, {u'0', QChar(0)}, {u'\\', u'\\'}};
    return all;
}

// None when it is not exactly that many digits, or no character has the number.
std::optional<QChar> characterOf(const QString &digits, const Number &number)
{
    constexpr int largestByte = 0xFF;
    if (digits.size() != number.digits)
        return std::nullopt;
    int value = 0;
    for (const QChar digit : digits) {
        // QString::toInt() would take a sign and blanks too.
        const int worth = QStringLiteral("0123456789abcdef").indexOf(digit.toLower());
        if (worth < 0 || worth >= number.base)
            return std::nullopt;
        value = value * number.base + worth;
    }
    constexpr qsizetype digitsOfUnicode = 4;
    if (number.digits != digitsOfUnicode && value > largestByte)
        return std::nullopt;
    return QChar(value);
}

} // namespace

QString extendedText(const QString &typed)
{
    QString text;
    for (qsizetype index = 0; index < typed.size(); ++index) {
        const QChar sign = typed[index];
        if (sign != u'\\' || index + 1 == typed.size()) {
            text += sign;
            continue;
        }
        const QChar next = typed[index + 1];
        if (const auto found = signs().constFind(next); found != signs().cend()) {
            text += *found;
            ++index;
            continue;
        }
        if (const auto found = numbers().constFind(next); found != numbers().cend()) {
            if (const std::optional<QChar> character = characterOf(typed.mid(index + 2, found->digits), *found)) {
                text += *character;
                index += 1 + found->digits;
                continue;
            }
        }
        text += sign;
    }
    return text;
}

} // namespace chrono_text
