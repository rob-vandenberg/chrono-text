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

#include "completion/path_finder.h"

#include "edit_commands/selected_path.h"

#include <QDir>
#include <QFileInfo>

#include <algorithm>

// --- Version ------------------------------------------------------------
// path_finder.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Paths with backslashes
// v0.2.79: Initial release

namespace chrono_text {

namespace {

#ifdef Q_OS_WIN
constexpr Qt::CaseSensitivity caseOfNames = Qt::CaseInsensitive;  // "users" and "Users" are one folder there
#else
constexpr Qt::CaseSensitivity caseOfNames = Qt::CaseSensitive;
#endif

} // namespace

bool isSeparator(QChar sign)
{
#ifdef Q_OS_WIN
    if (sign == u'\\')
        return true;
#endif
    return sign == u'/';
}

FoundPaths pathsFor(const QString &before, const QString &folder)
{
    const QString signs = QStringLiteral(" \t\"'`()[]{}<>=,;:|");
    const qsizetype lastSign = [&] {
        qsizetype place = before.size() - 1;
        while (place >= 0 && !signs.contains(before[place]))
            --place;
        return place;
    }();
    for (qsizetype start = 0; start <= lastSign + 1; ++start) {
        if (start > 0 && !signs.contains(before[start - 1]))
            continue;
        const QString typed = before.mid(start);
        const qsizetype slash = [&typed] {
            qsizetype place = typed.size() - 1;
            while (place >= 0 && !isSeparator(typed[place]))
                --place;
            return place;
        }();
        const bool isLast = start == lastSign + 1;
        if (slash < 0 && !isLast)
            continue;
        const QString name = typed.mid(slash + 1);
        const QChar separator = slash < 0 ? QDir::separator() : typed[slash];
        const QDir place(slash < 0 ? folder : slash == 0 ? QStringLiteral("/") : fullPathOf(typed.left(slash + 1), folder));
        if (!place.exists())
            continue;
        FoundPaths found{name.size(), {}};
        QDir::Filters filters = QDir::AllEntries | QDir::NoDotAndDotDot;
        if (name.startsWith(u'.'))
            filters |= QDir::Hidden;
        for (const QFileInfo &entry : place.entryInfoList(filters, QDir::Name)) {
            if (entry.fileName().startsWith(name, caseOfNames))
                found.names += entry.isDir() ? entry.fileName() + separator : entry.fileName();
        }
        if (isLast || !found.names.isEmpty())
            return found;
    }
    return {};
}

} // namespace chrono_text
