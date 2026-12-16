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

// --- Version ------------------------------------------------------------
// path_finder.cpp 0.2.79

// --- Version history ----------------------------------------------------
// v0.2.79: Initial release

namespace chrono_text {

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
        const qsizetype slash = typed.lastIndexOf(u'/');
        const bool isLast = start == lastSign + 1;
        if (slash < 0 && !isLast)
            continue;
        const QString name = typed.mid(slash + 1);
        const QDir place(slash < 0 ? folder : slash == 0 ? QStringLiteral("/") : fullPathOf(typed.left(slash + 1), folder));
        if (!place.exists())
            continue;
        FoundPaths found{name.size(), {}};
        QDir::Filters filters = QDir::AllEntries | QDir::NoDotAndDotDot;
        if (name.startsWith(u'.'))
            filters |= QDir::Hidden;
        for (const QFileInfo &entry : place.entryInfoList(filters, QDir::Name)) {
            if (entry.fileName().startsWith(name))
                found.names += entry.isDir() ? entry.fileName() + u'/' : entry.fileName();
        }
        if (isLast || !found.names.isEmpty())
            return found;
    }
    return {};
}

} // namespace chrono_text
