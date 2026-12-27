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


#include "user_languages/language_fields.h"

// --- Version ------------------------------------------------------------
// language_fields.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

namespace chrono_text::language_fields {

namespace {

const QString groupStart = QStringLiteral("((");
const QString groupEnd = QStringLiteral("))");

bool isSpace(QChar character)
{
    return character.unicode() >= 1 && character.unicode() <= 32;
}

// The end of the entry that starts here. `digits`: how many come before a "((".
qsizetype endOf(const QString &text, qsizetype start, qsizetype digits)
{
    qsizetype end = start;
    if (QStringView(text).mid(start + digits).startsWith(groupStart)) {
        if (const qsizetype close = text.indexOf(groupEnd, start + digits + groupStart.size()); close >= 0)
            end = close + groupEnd.size();
    }
    while (end < text.size() && !isSpace(text[end]))
        ++end;
    return end;
}

} // namespace

QStringList entriesIn(const QString &text)
{
    QStringList entries;
    for (qsizetype start = 0; start < text.size();) {
        if (isSpace(text[start])) {
            ++start;
            continue;
        }
        const qsizetype end = endOf(text, start, 0);
        entries.append(text.mid(start, end - start));
        start = end;
    }
    return entries;
}

std::vector<QStringList> fieldsIn(const QString &list, int count)
{
    std::vector<QStringList> fields(static_cast<std::size_t>(count));
    for (qsizetype start = 0; start < list.size();) {
        if (isSpace(list[start])) {
            ++start;
            continue;
        }
        const qsizetype end = endOf(list, start, 2);
        bool isNumber = false;
        const int field = QStringView(list).mid(start, 2).toInt(&isNumber);
        if (isNumber && field >= 0 && field < count && end > start + 2)
            fields[static_cast<std::size_t>(field)].append(list.mid(start + 2, end - start - 2));
        start = end;
    }
    return fields;
}

QString listOf(const QStringList &fields)
{
    QStringList entries;
    for (qsizetype field = 0; field < fields.size(); ++field) {
        const QString number = QStringLiteral("%1").arg(field, 2, 10, QLatin1Char('0'));
        const QStringList own = entriesIn(fields[field]);
        if (own.isEmpty())
            entries.append(number);
        for (const QString &entry : own)
            entries.append(number + entry);
    }
    return entries.join(QLatin1Char(' '));
}

QStringList alternativesOf(const QString &entry)
{
    if (!entry.startsWith(groupStart) || !entry.endsWith(groupEnd) || entry.size() < groupStart.size() + groupEnd.size())
        return {entry};
    QStringList texts;
    QString one;
    for (const QChar character : entry.mid(groupStart.size(), entry.size() - groupStart.size() - groupEnd.size()) + QLatin1Char(' ')) {
        if (!isSpace(character)) {
            one += character;
        } else if (!one.isEmpty()) {
            texts.append(one);
            one.clear();
        }
    }
    return texts;
}

} // namespace chrono_text::language_fields
