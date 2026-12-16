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

#include "documents/text_place.h"

#include "view/folding.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QEvent>

#include <algorithm>

// --- Version ------------------------------------------------------------
// text_place.cpp 0.2.80

// --- Version history ----------------------------------------------------
// v0.2.80: The folded parts; the first line is a line of the text, whatever is folded or wrapped
// v0.1.56: A text that is read again keeps its place
// v0.1.49: The place that waits can be read and changed
// v0.1.47: Initial release

namespace chrono_text {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;

// The position itself, or the nearest one that exists and does not stand inside a character.
std::int64_t existingPosition(const ScintillaEditBase *area, std::int64_t position)
{
    const sptr_t length = area->send(SCI_GETLENGTH);
    if (position <= 0)
        return 0;
    if (position >= length)
        return length;
    return area->send(SCI_POSITIONBEFORE, static_cast<uptr_t>(area->send(SCI_POSITIONAFTER, static_cast<uptr_t>(position))));
}

// Whether a line in view is longer than the part scrolled away at its left.
bool isTextInView(const ScintillaEditBase *area, int xOffset)
{
    const sptr_t first = area->send(SCI_GETFIRSTVISIBLELINE);
    const sptr_t last = std::min(first + area->send(SCI_LINESONSCREEN), area->send(SCI_GETLINECOUNT) - 1);
    for (sptr_t line = first; line <= last; ++line) {
        const sptr_t start = area->send(SCI_POSITIONFROMLINE, static_cast<uptr_t>(line));
        const sptr_t end = area->send(SCI_GETLINEENDPOSITION, static_cast<uptr_t>(line));
        if (area->send(SCI_POINTXFROMPOSITION, 0, end) - area->send(SCI_POINTXFROMPOSITION, 0, start) > xOffset)
            return true;
    }
    return false;
}

} // namespace

std::optional<TextPlace> waitingTextPlace(const ScintillaEditBase *area)
{
    const auto *restorer = area->findChild<TextPlaceRestorer *>(Qt::FindDirectChildrenOnly);
    if (restorer == nullptr || !restorer->isWaiting())
        return std::nullopt;
    return restorer->m_place;
}

void setWaitingTextPlace(ScintillaEditBase *area, const TextPlace &place)
{
    if (auto *restorer = area->findChild<TextPlaceRestorer *>(Qt::FindDirectChildrenOnly); restorer != nullptr)
        restorer->m_place = place;
}

TextPlace textPlace(const ScintillaEditBase *area)
{
    if (const std::optional<TextPlace> waiting = waitingTextPlace(area); waiting.has_value())
        return *waiting;
    const auto main = static_cast<uptr_t>(area->send(SCI_GETMAINSELECTION));
    TextPlace place;
    place.caret = area->send(SCI_GETSELECTIONNCARET, main);
    place.anchor = area->send(SCI_GETSELECTIONNANCHOR, main);
    place.view = TextPlace::View{area->send(SCI_DOCLINEFROMVISIBLE, static_cast<uptr_t>(area->send(SCI_GETFIRSTVISIBLELINE))), static_cast<int>(area->send(SCI_GETXOFFSET))};
    for (sptr_t line = area->send(SCI_CONTRACTEDFOLDNEXT, 0); line >= 0; line = area->send(SCI_CONTRACTEDFOLDNEXT, static_cast<uptr_t>(line + 1)))
        place.foldedLines.push_back(line);
    return place;
}

TextPlaceRestorer::TextPlaceRestorer(ScintillaEditBase *area, const TextPlace &place)
    : QObject(area)
    , m_area(area)
    , m_place(place)
{
    m_place.caret = existingPosition(area, place.caret);
    m_place.anchor = existingPosition(area, place.anchor);
    area->send(SCI_SETSELECTIONNCARET, 0, m_place.caret);
    area->send(SCI_SETSELECTIONNANCHOR, 0, m_place.anchor);
    area->viewport()->installEventFilter(this);
}

bool TextPlaceRestorer::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::Paint && !m_isDone) {
        if (isWaiting())
            showView();
        m_isDone = true;
        deleteLater();
    }
    return QObject::eventFilter(watched, event);
}

bool TextPlaceRestorer::isWaiting() const
{
    return !m_isDone && m_area->send(SCI_GETCURRENTPOS) == m_place.caret && m_area->send(SCI_GETANCHOR) == m_place.anchor
        && m_area->send(SCI_GETFIRSTVISIBLELINE) == 0 && m_area->send(SCI_GETXOFFSET) == 0;
}

void TextPlaceRestorer::showView()
{
    // The painting that is about to start shows the result: nothing is moved on the screen before it.
    QWidget *viewport = m_area->viewport();
    viewport->setUpdatesEnabled(false);
    folding::foldLines(m_area, m_place.foldedLines);
    if (m_place.view.has_value()) {
        m_area->send(SCI_SETFIRSTVISIBLELINE, static_cast<uptr_t>(m_area->send(SCI_VISIBLEFROMDOCLINE, static_cast<uptr_t>(std::max<std::int64_t>(m_place.view->firstLine, 0)))));
        const int xOffset = std::max(m_place.view->xOffset, 0);
        if (!m_place.isTextChanged || isTextInView(m_area, xOffset)) {
            // The scroll bar reaches at least that far, as it did after typing there.
            const int width = xOffset + viewport->width();
            if (width > m_area->send(SCI_GETSCROLLWIDTH))
                m_area->send(SCI_SETSCROLLWIDTH, static_cast<uptr_t>(width));
            m_area->send(SCI_SETXOFFSET, static_cast<uptr_t>(xOffset));
        }
    } else {
        m_area->send(SCI_SCROLLCARET);
    }
    m_area->send(SCI_CHOOSECARETX);  // the column that the up and down keys keep
    viewport->setUpdatesEnabled(true);
}

ReloadPlace::ReloadPlace(const ScintillaEditBase *area)
    : m_place(textPlace(area))
    , m_caret(spotOf(area, m_place.caret))
    , m_anchor(spotOf(area, m_place.anchor))
{
}

ReloadPlace::Spot ReloadPlace::spotOf(const ScintillaEditBase *area, std::int64_t position)
{
    Spot spot;
    spot.line = area->send(SCI_LINEFROMPOSITION, static_cast<uptr_t>(position));
    spot.offset = position - area->send(SCI_POSITIONFROMLINE, static_cast<uptr_t>(spot.line));
    return spot;
}

std::int64_t ReloadPlace::positionOf(const ScintillaEditBase *area, const Spot &spot)
{
    if (spot.line >= area->send(SCI_GETLINECOUNT))
        return area->send(SCI_GETLENGTH);
    const auto line = static_cast<uptr_t>(spot.line);
    return std::min<std::int64_t>(area->send(SCI_POSITIONFROMLINE, line) + spot.offset, area->send(SCI_GETLINEENDPOSITION, line));
}

void ReloadPlace::putBack(ScintillaEditBase *area) const
{
    TextPlace place = m_place;
    place.caret = positionOf(area, m_caret);
    place.anchor = positionOf(area, m_anchor);
    place.isTextChanged = true;
    // None of the lines in view is there any more: the last page of the text, and not only its last line.
    if (const sptr_t lines = area->send(SCI_GETLINECOUNT); place.view.has_value() && place.view->firstLine >= lines)
        place.view->firstLine = std::max<std::int64_t>(0, lines - area->send(SCI_LINESONSCREEN));
    qDeleteAll(area->findChildren<TextPlaceRestorer *>(Qt::FindDirectChildrenOnly));
    area->send(SCI_SETFIRSTVISIBLELINE, 0);
    area->send(SCI_SETXOFFSET, 0);
    new TextPlaceRestorer(area, place);  // the text area owns it
    area->viewport()->update();
}

} // namespace chrono_text
