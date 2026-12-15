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

#include "documents/column_numbers.h"

#include <QCoreApplication>

#include <algorithm>

// --- Version ------------------------------------------------------------
// column_numbers.cpp 0.0.26

// --- Version history ----------------------------------------------------
// v0.0.26: Initial release

namespace chrono_text::column_numbers {

namespace {

int base(Format format)
{
    switch (format) {
    case Format::Hex:
        return 16;
    case Format::Octal:
        return 8;
    case Format::Binary:
        return 2;
    case Format::Decimal:
        break;
    }
    return 10;
}

QString written(unsigned long long number, const Sequence &sequence)
{
    QString text = QString::number(number, base(sequence.format));
    return sequence.upperCase ? text.toUpper() : text;
}

} // namespace

std::optional<unsigned long long> read(const QString &field, Format format)
{
    if (field.isEmpty())
        return 0ULL;
    const int radix = base(format);
    for (const QChar character : field) {
        const int digit = character.isDigit() && character.unicode() < 128 ? character.digitValue()
                          : (character.toLower() >= u'a' && character.toLower() <= u'f') ? character.toLower().unicode() - u'a' + 10
                                                                                           : -1;
        if (digit < 0 || digit >= radix)
            return std::nullopt;
    }
    bool ok = false;
    const unsigned long long number = field.toULongLong(&ok, radix);
    if (!ok)
        return std::nullopt;
    return number;
}

QString invalidTitle()
{
    return QCoreApplication::translate("ColumnEditor", "Invalid Numeric Entry");
}

QString invalidText(const QString &field, Format format)
{
    QString rule;
    switch (format) {
    case Format::Hex:
        rule = QCoreApplication::translate("ColumnEditor", "Hex numbers use 0-9, A-F!");
        break;
    case Format::Octal:
        rule = QCoreApplication::translate("ColumnEditor", "Oct numbers only use 0-7!");
        break;
    case Format::Binary:
        rule = QCoreApplication::translate("ColumnEditor", "Bin numbers only use 0-1!");
        break;
    case Format::Decimal:
        rule = QCoreApplication::translate("ColumnEditor", "Decimal numbers only use 0-9!");
        break;
    }
    return QCoreApplication::translate("ColumnEditor", "Entered string \"%1\":").arg(field) + QLatin1Char('\n') + rule;
}

QStringList numbers(const Sequence &sequence, int count)
{
    QStringList result;
    if (count <= 0)
        return result;
    const unsigned long long repeat = std::max<unsigned long long>(sequence.repeat, 1);
    const auto numberAt = [&](int index) {
        return sequence.initial + (static_cast<unsigned long long>(index) / repeat) * sequence.increase;
    };
    const auto width = static_cast<int>(std::max(written(numberAt(0), sequence).size(), written(numberAt(count - 1), sequence).size()));
    for (int index = 0; index < count; ++index) {
        const QString text = written(numberAt(index), sequence);
        switch (sequence.leading) {
        case Leading::Zeros:
            result << text.rightJustified(width, QLatin1Char('0'));
            break;
        case Leading::Spaces:
            result << text.rightJustified(width, QLatin1Char(' '));
            break;
        case Leading::None:
            result << text;
            break;
        }
    }
    return result;
}

} // namespace chrono_text::column_numbers
