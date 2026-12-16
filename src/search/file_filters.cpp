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

#include "search/file_filters.h"

#include <QStringList>

#include <algorithm>

// --- Version ------------------------------------------------------------
// file_filters.cpp 0.2.73

// --- Version history ----------------------------------------------------
// v0.2.73: Initial release

namespace chrono_text {

namespace {

QRegularExpression expressionFor(const QString &name, bool isAtAnyDepth = false)
{
    QString pattern = QRegularExpression::escape(name);
    pattern.replace(QStringLiteral("\\*"), QStringLiteral(".*")).replace(QStringLiteral("\\?"), QStringLiteral("."));
    return QRegularExpression(QRegularExpression::anchoredPattern((isAtAnyDepth ? QStringLiteral("(?:.*/)?") : QString()) + pattern),
                              QRegularExpression::CaseInsensitiveOption | QRegularExpression::DotMatchesEverythingOption);
}

bool matchesOneOf(const std::vector<QRegularExpression> &expressions, const QString &text)
{
    return std::any_of(expressions.begin(), expressions.end(), [&text](const QRegularExpression &each) { return each.match(text).hasMatch(); });
}

} // namespace

FileFilters::FileFilters(const QString &filters)
{
    static const QRegularExpression separators(QStringLiteral("[\\s;]+"));
    for (QString filter : filters.split(separators, Qt::SkipEmptyParts)) {
        filter.replace(u'\\', u'/');
        const bool isLeftOut = filter.startsWith(u'!');
        if (isLeftOut)
            filter.remove(0, 1);
        const bool isAtAnyDepth = isLeftOut && filter.startsWith(QStringLiteral("+/"));
        if (isAtAnyDepth)
            filter.remove(0, 1);
        if (isLeftOut && filter.contains(u'/')) {
            while (filter.startsWith(u'/'))
                filter.remove(0, 1);
            while (filter.endsWith(u'/'))
                filter.chop(1);
            if (!filter.isEmpty())
                m_foldersLeftOut.push_back(expressionFor(filter, isAtAnyDepth));
            continue;
        }
        if (filter.isEmpty())
            continue;
        // The old name for every file, also one without a dot.
        (isLeftOut ? m_leftOut : m_taken).push_back(expressionFor(filter == QLatin1String("*.*") ? QStringLiteral("*") : filter));
    }
}

bool FileFilters::takesFile(const QString &name) const
{
    return (m_taken.empty() || matchesOneOf(m_taken, name)) && !matchesOneOf(m_leftOut, name);
}

bool FileFilters::leavesOutFolder(const QString &path) const
{
    return matchesOneOf(m_foldersLeftOut, path);
}

} // namespace chrono_text
