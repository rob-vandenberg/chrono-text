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

#include "documents/line_gaps.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QPainter>

#include <algorithm>

// --- Version ------------------------------------------------------------
// line_gaps.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;

sptr_t ask(const ScintillaEditBase *area, unsigned int message, sptr_t value = 0)
{
    return area->send(message, static_cast<uptr_t>(value));
}

} // namespace

LineGaps *LineGaps::find(const ScintillaEditBase *area)
{
    return area->findChild<LineGaps *>(Qt::FindDirectChildrenOnly);
}

LineGaps::LineGaps(ScintillaEditBase *area)
    : QObject(area)
    , m_area(area)
{
    // Annotations of Scintilla: they belong to the lines, and only this text area shows them.
    m_area->send(SCI_ANNOTATIONSETVISIBLE, ANNOTATION_STANDARD);
}

LineGaps::~LineGaps()
{
    // While the text area itself goes, it is no text area any more.
    if (qobject_cast<ScintillaEditBase *>(parent()) == nullptr)
        return;
    m_area->send(SCI_ANNOTATIONSETVISIBLE, ANNOTATION_HIDDEN);
    m_area->send(SCI_ANNOTATIONCLEARALL);
}

void LineGaps::setColors(const QColor &background, const QColor &pattern)
{
    m_background = background;
    m_pattern = pattern;
    m_area->viewport()->update();
}

void LineGaps::set(const std::vector<LineGap> &gaps)
{
    const sptr_t lines = ask(m_area, SCI_GETLINECOUNT);
    std::vector<std::pair<sptr_t, int>> changes;
    auto next = gaps.begin();
    for (sptr_t line = 0; line < lines; ++line) {
        const bool hasOne = next != gaps.end() && next->line == line;
        const int rows = hasOne ? std::min(next->rows, most) : 0;
        if (hasOne)
            ++next;
        if (ask(m_area, SCI_ANNOTATIONGETLINES, line) != rows)
            changes.emplace_back(line, rows);
    }
    m_gaps = gaps;
    m_rowsBefore.assign(1, 0);
    for (const LineGap &gap : m_gaps)
        m_rowsBefore.push_back(m_rowsBefore.back() + gap.rows);
    if (changes.empty()) {
        m_area->viewport()->update();
        return;
    }
    // Many at once would lay out the scroll bars again for each.
    constexpr std::size_t many = 100;
    const bool isHidden = changes.size() > many;
    if (isHidden)
        m_area->send(SCI_ANNOTATIONSETVISIBLE, ANNOTATION_HIDDEN);
    for (const auto &[line, rows] : changes) {
        if (rows == 0) {
            m_area->send(SCI_ANNOTATIONSETTEXT, static_cast<uptr_t>(line), 0);
            continue;
        }
        const QByteArray text = rows == 1 ? QByteArrayLiteral(" ") : QByteArray(rows - 1, '\n');
        m_area->send(SCI_ANNOTATIONSETTEXT, static_cast<uptr_t>(line), reinterpret_cast<sptr_t>(text.constData()));
    }
    if (isHidden)
        m_area->send(SCI_ANNOTATIONSETVISIBLE, ANNOTATION_STANDARD);
    m_area->viewport()->update();
}

// The first of them for which `isBelow` is true; they stand in the order of the text. The Document Map asks for every row it draws.
template <typename Test>
std::size_t LineGaps::firstBelow(const Test &isBelow) const
{
    std::size_t from = 0;
    std::size_t to = m_gaps.size();
    while (from < to) {
        const std::size_t middle = from + (to - from) / 2;
        // The space ends where the next line starts.
        if (isBelow(ask(m_area, SCI_VISIBLEFROMDOCLINE, m_gaps[middle].line + 1) - m_gaps[middle].rows, middle))
            to = middle;
        else
            from = middle + 1;
    }
    return from;
}

std::int64_t LineGaps::textRow(std::int64_t shownRow) const
{
    const std::size_t below = firstBelow([&](std::int64_t start, std::size_t) { return start >= shownRow; });
    if (below == 0)
        return shownRow;
    // It can be in the last one above it.
    const LineGap &last = m_gaps[below - 1];
    const std::int64_t start = ask(m_area, SCI_VISIBLEFROMDOCLINE, last.line + 1) - last.rows;
    return shownRow - m_rowsBefore[below - 1] - std::min<std::int64_t>(last.rows, shownRow - start);
}

std::int64_t LineGaps::shownRow(std::int64_t textRow) const
{
    if (m_gaps.empty())
        return textRow;
    return textRow + m_rowsBefore[firstBelow([&](std::int64_t start, std::size_t gap) { return start - m_rowsBefore[gap] > textRow; })];
}

std::int64_t LineGaps::rows() const
{
    return m_gaps.empty() ? 0 : m_rowsBefore.back();
}

void LineGaps::paint(QPainter &painter, const QRect &place, const QColor &background, const QColor &pattern, std::int64_t offset)
{
    constexpr int patternSize = 8;
    painter.fillRect(place, background);
    painter.setBrushOrigin(0, static_cast<int>(-(offset % patternSize)));
    painter.fillRect(place, QBrush(pattern, Qt::BDiagPattern));
}

void LineGaps::paint(QPainter &painter) const
{
    const auto height = static_cast<int>(ask(m_area, SCI_TEXTHEIGHT));
    const sptr_t top = ask(m_area, SCI_GETFIRSTVISIBLELINE);
    const sptr_t bottom = top + m_area->viewport()->height() / std::max(1, height) + 1;
    const sptr_t lines = ask(m_area, SCI_GETLINECOUNT);
    for (sptr_t row = top; row <= bottom;) {
        const sptr_t line = ask(m_area, SCI_DOCLINEFROMVISIBLE, row);
        const sptr_t end = ask(m_area, SCI_VISIBLEFROMDOCLINE, line + 1);
        if (const auto rows = static_cast<int>(ask(m_area, SCI_ANNOTATIONGETLINES, line)); rows > 0) {
            const auto known = std::lower_bound(m_gaps.begin(), m_gaps.end(), line, [](const LineGap &gap, sptr_t number) { return gap.line < number; });
            const int plain = known != m_gaps.end() && known->line == line ? known->plainRows : 0;
            const auto from = static_cast<int>(std::max(end - rows, top) - top);
            const auto to = static_cast<int>(std::min(end - plain, bottom + 1) - top);
            if (to > from)
                paint(painter, QRect(0, from * height, m_area->viewport()->width(), (to - from) * height), m_background, m_pattern, static_cast<std::int64_t>(top) * height);
        }
        if (line + 1 >= lines || end <= row)
            break;
        row = end;
    }
}

} // namespace chrono_text
