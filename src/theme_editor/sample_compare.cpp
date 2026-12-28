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

#include "theme_editor/sample_compare.h"

#include "documents/line_gaps.h"
#include "editor_themes/own_parts.h"

#include <ScintillaEditBase.h>

#include <QPainter>
#include <QWidget>

// --- Version ------------------------------------------------------------
// sample_compare.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

namespace {

constexpr int rowsOfSpace = 2;

int ask(const ScintillaEditBase *area, unsigned int message, int first = 0, Scintilla::sptr_t second = 0)
{
    return static_cast<int>(area->send(message, static_cast<Scintilla::uptr_t>(first), second));
}

} // namespace

SampleCompare::SampleCompare(ScintillaEditBase *area, const Lines &lines)
    : m_area(area)
    , m_lines(lines)
    , m_look(area)
{
    for (std::size_t mark = 0; mark < m_lines.size(); ++mark)
        compare_look::setMark(m_area, m_lines[mark], static_cast<compare_look::Mark>(mark));
    const QByteArray rows(rowsOfSpace - 1, '\n');
    ask(m_area, SCI_ANNOTATIONSETTEXT, m_lines.back(), reinterpret_cast<Scintilla::sptr_t>(rows.constData()));
}

void SampleCompare::show(const TextTheme &theme)
{
    m_look.showMarks(theme);
}

QRect SampleCompare::space() const
{
    const int height = sample_place::lineHeight(m_area);
    const int line = m_lines.back();
    const int top = sample_place::top(m_area, sample_place::lineStart(m_area, line)) + ask(m_area, SCI_WRAPCOUNT, line) * height;
    return {0, top, m_area->viewport()->width(), rowsOfSpace * height};
}

void SampleCompare::paintSpace(QPainter &painter) const
{
    LineGaps::paint(painter, space(), m_look.colors().space, m_look.colors().pattern, 0);
}

std::vector<SampleSpot> SampleCompare::spots() const
{
    const std::array<const QString *, compare_look::marks> parts{&own_parts::compareAdded, &own_parts::compareRemoved, &own_parts::compareChanged, &own_parts::compareMoved};
    const int height = sample_place::lineHeight(m_area);
    const int left = sample_place::leftOfText(m_area) - ask(m_area, SCI_GETMARGINWIDTHN, compare_look::margin);
    std::vector<SampleSpot> spots;
    for (std::size_t mark = 0; mark < m_lines.size(); ++mark) {
        const int line = m_lines[mark];
        const int start = sample_place::lineStart(m_area, line);
        spots.push_back({*parts[mark], QRect(left, sample_place::top(m_area, start), m_area->viewport()->width() - left, ask(m_area, SCI_WRAPCOUNT, line) * height), start});
    }
    spots.push_back({own_parts::compareSpace, space(), sample_place::lineEnd(m_area, m_lines.back())});
    return spots;
}

} // namespace chrono_text
