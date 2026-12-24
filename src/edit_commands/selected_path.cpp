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

#include "edit_commands/selected_path.h"

#include "search/text_search.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QDir>
#include <QRegularExpression>

// --- Version ------------------------------------------------------------
// selected_path.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: A name that no file can have, in one place
// v0.2.76: Initial release

namespace chrono_text {

QString typedPath(ScintillaEditBase *area)
{
    if (text_search::hasSelection(area))
        return text_search::textOf(area, text_search::selection(area)).trimmed();
    const auto caret = static_cast<Scintilla::uptr_t>(area->send(SCI_GETCURRENTPOS));
    const auto line = static_cast<Scintilla::uptr_t>(area->send(SCI_LINEFROMPOSITION, caret));
    const auto isPart = [area](Scintilla::sptr_t place) {
        constexpr QByteArrayView others(" \t\"'`<>|()[]{},;=");
        return !others.contains(static_cast<char>(area->send(SCI_GETCHARAT, static_cast<Scintilla::uptr_t>(place))));
    };
    const Scintilla::sptr_t lineStart = area->send(SCI_POSITIONFROMLINE, line);
    const Scintilla::sptr_t lineEnd = area->send(SCI_GETLINEENDPOSITION, line);
    auto start = static_cast<Scintilla::sptr_t>(caret);
    auto end = start;
    while (start > lineStart && isPart(start - 1))
        --start;
    while (end < lineEnd && isPart(end))
        ++end;
    return text_search::textOf(area, {start, end});
}

QString fullPathOf(const QString &typed, const QString &folder)
{
#ifdef Q_OS_WIN
    static const QRegularExpression variable(QStringLiteral("\\$(?:\\{(\\w+)\\}|(\\w+))|%([\\w()]+)%"));  // also %ProgramFiles(x86)%
#else
    static const QRegularExpression variable(QStringLiteral("\\$(?:\\{(\\w+)\\}|(\\w+))"));
#endif
    QString path;
    qsizetype from = 0;
    for (const QRegularExpressionMatch &match : variable.globalMatch(typed)) {
        const QString name = match.captured(1) + match.captured(2) + match.captured(3);
        path += QStringView(typed).sliced(from, match.capturedStart() - from);
        path += qEnvironmentVariableIsSet(name.toUtf8().constData()) ? qEnvironmentVariable(name.toUtf8().constData()) : match.captured();
        from = match.capturedEnd();
    }
    path += QStringView(typed).sliced(from);
    if (path == QStringLiteral("~") || QDir::fromNativeSeparators(path).startsWith(QStringLiteral("~/")))
        path.replace(0, 1, QDir::homePath());
    return path.isEmpty() ? path : QDir::cleanPath(QDir(folder).absoluteFilePath(path));
}

QString selectedWords(ScintillaEditBase *area)
{
    text_search::Range range = text_search::selection(area);
    if (!text_search::hasSelection(area)) {
        const auto caret = static_cast<Scintilla::uptr_t>(area->send(SCI_GETCURRENTPOS));
        range = {area->send(SCI_WORDSTARTPOSITION, caret, 1), area->send(SCI_WORDENDPOSITION, caret, 1)};
    }
    constexpr text_search::Position most = 2000;  // bytes: a longer address is refused by every search engine
    if (range.end - range.start > most)
        range.end = area->send(SCI_POSITIONBEFORE, static_cast<Scintilla::uptr_t>(range.start + most));
    return text_search::textOf(area, range).simplified();
}

} // namespace chrono_text
