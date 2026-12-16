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

#include "documents/margin_marks.h"

#include "documents/bookmarks.h"
#include "documents/changed_lines.h"
#include "documents/text_look.h"
#include "documents/text_theme.h"
#include "view/hidden_lines.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QColor>

#include <QImage>
#include <QPainter>

#include <algorithm>
#include <array>
#include <cmath>

// --- Version ------------------------------------------------------------
// margin_marks.cpp 0.2.80

// --- Version history ----------------------------------------------------
// v0.2.80: The marks of hidden lines, of which a click brings the lines back
// v0.2.70: Initial release

namespace chrono_text {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;

constexpr uptr_t bookmarkMargin = 1;
constexpr uptr_t changeMargin = 2;
constexpr int narrowestChanges = 4;  // pixels
constexpr int linesPerChange = 4;    // the height of a line, divided by this, is the width of the changes

// No theme has a colour for the bookmarks themselves.
constexpr QRgb bookmarkFill = 0xFF4A90D9;
constexpr QRgb bookmarkEdge = 0xFF1F5F9F;

struct Kind {
    const char *part;
    int marker;
    int insertion;  // the indicators in the text
    int deletion;
};
constexpr std::array<Kind, 4> kinds{{
    {"Change History revert origin", SC_MARKNUM_HISTORY_REVERTED_TO_ORIGIN, INDICATOR_HISTORY_REVERTED_TO_ORIGIN_INSERTION, INDICATOR_HISTORY_REVERTED_TO_ORIGIN_DELETION},
    {"Change History saved", SC_MARKNUM_HISTORY_SAVED, INDICATOR_HISTORY_SAVED_INSERTION, INDICATOR_HISTORY_SAVED_DELETION},
    {"Change History modified", SC_MARKNUM_HISTORY_MODIFIED, INDICATOR_HISTORY_MODIFIED_INSERTION, INDICATOR_HISTORY_MODIFIED_DELETION},
    {"Change History revert modified", SC_MARKNUM_HISTORY_REVERTED_TO_MODIFIED, INDICATOR_HISTORY_REVERTED_TO_MODIFIED_INSERTION,
     INDICATOR_HISTORY_REVERTED_TO_MODIFIED_DELETION},
}};

sptr_t scintillaColour(const QColor &colour)
{
    return colour.red() | (colour.green() << 8) | (colour.blue() << 16);
}

} // namespace

MarginMarks *MarginMarks::of(ScintillaEditBase *area)
{
    auto *marks = area->findChild<MarginMarks *>(Qt::FindDirectChildrenOnly);
    return marks != nullptr ? marks : new MarginMarks(area);
}

MarginMarks::MarginMarks(ScintillaEditBase *area)
    : QObject(area)
    , m_area(area)
{
    sptr_t changes = 0;
    for (const Kind &kind : kinds)
        changes |= sptr_t(1) << kind.marker;
    m_area->send(SCI_SETMARGINTYPEN, bookmarkMargin, SC_MARGIN_COLOUR);
    m_area->send(SCI_SETMARGINMASKN, bookmarkMargin, sptr_t(1) << bookmarks::marker | sptr_t(1) << HiddenLines::beginMarker | sptr_t(1) << HiddenLines::endMarker);
    m_area->send(SCI_SETMARGINSENSITIVEN, bookmarkMargin, 1);
    m_area->send(SCI_SETMARGINTYPEN, changeMargin, SC_MARGIN_COLOUR);
    m_area->send(SCI_SETMARGINMASKN, changeMargin, changes);
    m_area->send(SCI_MARKERSETFORE, bookmarks::marker, scintillaColour(QColor(bookmarkEdge)));
    m_area->send(SCI_MARKERSETBACK, bookmarks::marker, scintillaColour(QColor(bookmarkFill)));
    connect(m_area, &ScintillaEditBase::zoom, this, &MarginMarks::fit);
    connect(m_area, &ScintillaEditBase::marginClicked, this, [this](Scintilla::Position position, Scintilla::KeyMod, int margin) {
        if (static_cast<uptr_t>(margin) != bookmarkMargin)
            return;
        const sptr_t line = m_area->send(SCI_LINEFROMPOSITION, static_cast<uptr_t>(position));
        if (!HiddenLines::of(m_area)->showAt(line) && m_showsBookmarks)
            bookmarks::toggleAt(m_area, line);
    });
    connect(HiddenLines::of(m_area), &HiddenLines::changed, this, &MarginMarks::fit);
}

void MarginMarks::show(const TextTheme &theme, const MarginsLook &look)
{
    m_showsBookmarks = look.showsBookmarks;
    m_showsChanges = look.showsChangesInMargin;
    // A mark without its margin would colour the whole line.
    m_area->send(SCI_MARKERDEFINE, bookmarks::marker, m_showsBookmarks ? SC_MARK_CIRCLE : SC_MARK_EMPTY);
    const auto marginColour = [this, &theme](const char *part) {
        const ThemeStyle *style = theme.global(QLatin1String(part));
        return style != nullptr && style->background ? scintillaColour(*style->background) : m_area->send(SCI_STYLEGETBACK, STYLE_LINENUMBER);
    };
    m_area->send(SCI_SETMARGINBACKN, bookmarkMargin, marginColour("Bookmark margin"));
    m_area->send(SCI_SETMARGINBACKN, changeMargin, marginColour("Change History margin"));
    for (const Kind &kind : kinds) {
        const auto marker = static_cast<uptr_t>(kind.marker);
        m_area->send(SCI_MARKERDEFINE, marker, m_showsChanges ? SC_MARK_FULLRECT : SC_MARK_EMPTY);
        const ThemeStyle *style = theme.global(QLatin1String(kind.part));
        if (style == nullptr || !style->foreground)
            continue;
        const sptr_t colour = scintillaColour(*style->foreground);
        m_area->send(SCI_MARKERSETFORE, marker, colour);
        m_area->send(SCI_MARKERSETBACK, marker, style->background ? scintillaColour(*style->background) : colour);
        for (const int indicator : {kind.insertion, kind.deletion})
            m_area->send(SCI_INDICSETFORE, static_cast<uptr_t>(indicator), colour);
    }
    const ThemeStyle *fold = theme.global(QStringLiteral("Fold"));
    m_hiddenColor = fold != nullptr && fold->foreground ? *fold->foreground : QColor(Qt::gray);
    changed_lines::showInText(m_area, look.showsChangesInText);
    fit();
}

void MarginMarks::drawHiddenMarks(int height)
{
    const double ratio = m_area->devicePixelRatioF();
    const int size = std::max(8, static_cast<int>(std::lround(height * ratio)));
    constexpr double percent = 100;
    m_area->send(SCI_RGBAIMAGESETWIDTH, static_cast<uptr_t>(size));
    m_area->send(SCI_RGBAIMAGESETHEIGHT, static_cast<uptr_t>(size));
    m_area->send(SCI_RGBAIMAGESETSCALE, static_cast<uptr_t>(std::lround(ratio * percent)));
    for (const bool isBegin : {true, false}) {
        QImage image(size, size, QImage::Format_RGBA8888);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(m_hiddenColor);
        // Both point at the lines that aren't there: down from the line above, up from the line below.
        const double side = size * 0.3;
        const double middle = size / 2.0;
        const double edge = isBegin ? size - 1.0 : 1.0;
        const double base = isBegin ? edge - side : edge + side;
        painter.drawPolygon(QPolygonF({QPointF(middle - side, base), QPointF(middle + side, base), QPointF(middle, edge)}));
        painter.end();
        m_area->send(SCI_MARKERDEFINERGBAIMAGE, isBegin ? HiddenLines::beginMarker : HiddenLines::endMarker, reinterpret_cast<sptr_t>(image.constBits()));
    }
}

void MarginMarks::fit()
{
    const auto line = static_cast<int>(m_area->send(SCI_TEXTHEIGHT));
    const auto set = [this](uptr_t margin, int width) {
        if (m_area->send(SCI_GETMARGINWIDTHN, margin) != width)
            m_area->send(SCI_SETMARGINWIDTHN, margin, width);
    };
    // The arrows are the only way back: they have their margin whatever Settings says.
    const bool hasHidden = !HiddenLines::of(m_area)->blocks().empty();
    if (hasHidden)
        drawHiddenMarks(line);
    set(bookmarkMargin, m_showsBookmarks || hasHidden ? line : 0);
    set(changeMargin, m_showsChanges ? std::max(line / linesPerChange, narrowestChanges) : 0);
}

} // namespace chrono_text
