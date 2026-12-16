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

#include "documents/tags.h"

#include <ScintillaEditBase.h>
#include <SciLexer.h>
#include <Scintilla.h>

#include <QList>

#include <algorithm>

// --- Version ------------------------------------------------------------
// tags.cpp 0.2.77

// --- Version history ----------------------------------------------------
// v0.2.77: Initial release

namespace chrono_text {

namespace tags {

namespace {

struct Part {
    qsizetype start = 0;
    QByteArray text;
};

Part textBefore(ScintillaEditBase *area, qsizetype place, qsizetype most)
{
    const qsizetype start = std::max<qsizetype>(0, place - most);
    return {start, QByteArray(reinterpret_cast<const char *>(area->send(SCI_GETRANGEPOINTER, static_cast<Scintilla::uptr_t>(start), place - start)), place - start)};
}

QByteArray nameAt(const QByteArray &text, qsizetype start)
{
    qsizetype end = start;
    while (end < text.size() && !QByteArrayView(" \t\r\n/>").contains(text[end]))
        ++end;
    return text.sliced(start, end - start);
}

// In HTML alone; capitals don't count there.
bool hasNoEnd(const QByteArray &name)
{
    static const QList<QByteArray> alone{"area", "base", "br", "col", "embed", "hr", "img", "input", "link", "meta", "source", "track", "wbr"};
    return alone.contains(name.toLower());
}

} // namespace

std::optional<qsizetype> startTagBefore(ScintillaEditBase *area, qsizetype place)
{
    constexpr qsizetype longestTag = 10'000;
    Part part = textBefore(area, place, longestTag);
    while (part.text.endsWith(' ') || part.text.endsWith('\t'))
        part.text.chop(1);
    const qsizetype start = part.text.lastIndexOf('<');
    if (!part.text.endsWith('>') || part.text.endsWith("/>") || part.text.endsWith("->") || part.text.endsWith("?>") || part.text.endsWith("%>") || start < 0)
        return std::nullopt;
    const QByteArray name = nameAt(part.text, start + 1);
    if (name.isEmpty() || name.startsWith('!') || name.startsWith('?') || name.startsWith('%') || part.text[start + 1] == '/')
        return std::nullopt;
    if (area->send(SCI_GETLEXER) != SCLEX_XML && hasNoEnd(name))
        return std::nullopt;
    return part.start + start;
}

std::optional<qsizetype> startOfPair(ScintillaEditBase *area, const QByteArray &name, qsizetype place)
{
    constexpr qsizetype most = 1'000'000;
    const Part part = textBefore(area, place, most);
    int depth = 0;
    for (qsizetype start = part.text.lastIndexOf('<'); start >= 0; start = start == 0 ? -1 : part.text.lastIndexOf('<', start - 1)) {
        const bool isEnd = part.text.mid(start + 1, 1) == "/";
        if (nameAt(part.text, start + (isEnd ? 2 : 1)).compare(name, Qt::CaseInsensitive) != 0)
            continue;
        const qsizetype end = part.text.indexOf('>', start);
        if (isEnd)
            ++depth;
        else if (end > 0 && part.text[end - 1] == '/')
            continue;
        else if (depth-- == 0)
            return part.start + start;
    }
    return std::nullopt;
}

} // namespace tags

} // namespace chrono_text
