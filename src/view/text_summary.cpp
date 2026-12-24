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

#include "view/text_summary.h"

#include "documents/document.h"
#include "files_on_disk/shown_path.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QCoreApplication>
#include <QDateTime>
#include <QFileInfo>
#include <QStringList>

// --- Version ------------------------------------------------------------
// text_summary.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Paths are shown as Windows writes them
// v1.0.139: Localization is called Regional Formats
// v0.2.81: Initial release

namespace chrono_text {

using Scintilla::sptr_t;
using Scintilla::uptr_t;

TextSummary summaryOf(const ScintillaEditBase *area)
{
    TextSummary summary;
    summary.lines = area->send(SCI_GETLINECOUNT);
    summary.bytes = area->send(SCI_GETLENGTH);
    const auto *text = reinterpret_cast<const char *>(area->send(SCI_GETCHARACTERPOINTER));
    bool isInWord = false;
    constexpr unsigned char followMask = 0xC0;
    constexpr unsigned char follows = 0x80;
    for (qint64 at = 0; at < summary.bytes; ++at) {
        const char byte = text[at];
        const bool isLineEnd = byte == '\n' || byte == '\r';
        if (!isLineEnd && (static_cast<unsigned char>(byte) & followMask) != follows)
            ++summary.characters;
        const bool isSpace = isLineEnd || byte == ' ' || byte == '\t' || byte == '\f' || byte == '\v';
        if (!isSpace && !isInWord)
            ++summary.words;
        isInWord = !isSpace;
    }
    for (uptr_t range = 0; range < static_cast<uptr_t>(area->send(SCI_GETSELECTIONS)); ++range) {
        const sptr_t start = area->send(SCI_GETSELECTIONNSTART, range);
        const sptr_t end = area->send(SCI_GETSELECTIONNEND, range);
        if (start == end)
            continue;
        ++summary.selectedRanges;
        summary.selectedBytes += end - start;
        summary.selectedCharacters += area->send(SCI_COUNTCHARACTERS, static_cast<uptr_t>(start), end);
    }
    return summary;
}

QString summaryText(const Document &document, const CRegionalFormats &regionalFormats)
{
    const auto translated = [](const char *text) { return QCoreApplication::translate("Summary", text); };
    const auto number = [&](qint64 value) { return regionalFormats.number(static_cast<double>(value), 0); };
    const auto moment = [&](const QDateTime &time) { return regionalFormats.date(time.date()) + QLatin1Char(' ') + regionalFormats.time(time.time()); };
    QStringList lines;
    const auto add = [&](const char *name, const QString &value) { lines << translated(name) + QLatin1Char(' ') + value; };
    if (!document.isNew()) {
        const QFileInfo file(document.path());
        add(QT_TRANSLATE_NOOP("Summary", "Path:"), shownPath(document.path()));
        // Not every disk keeps when a file was made.
        if (const QDateTime created = file.birthTime(); created.isValid())
            add(QT_TRANSLATE_NOOP("Summary", "Created:"), moment(created));
        if (file.exists())
            add(QT_TRANSLATE_NOOP("Summary", "Modified:"), moment(file.lastModified()));
        lines << QString();
    }
    const TextSummary summary = summaryOf(document.textArea());
    add(QT_TRANSLATE_NOOP("Summary", "Characters (without line endings):"), number(summary.characters));
    add(QT_TRANSLATE_NOOP("Summary", "Words:"), number(summary.words));
    add(QT_TRANSLATE_NOOP("Summary", "Lines:"), number(summary.lines));
    add(QT_TRANSLATE_NOOP("Summary", "Length in bytes:"), number(summary.bytes));
    lines << QString();
    add(QT_TRANSLATE_NOOP("Summary", "Selected characters:"), number(summary.selectedCharacters));
    add(QT_TRANSLATE_NOOP("Summary", "Selected bytes:"), number(summary.selectedBytes));
    add(QT_TRANSLATE_NOOP("Summary", "Selected ranges:"), number(summary.selectedRanges));
    return lines.join(QLatin1Char('\n'));
}

} // namespace chrono_text
