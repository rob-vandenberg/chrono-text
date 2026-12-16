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

#include "edit_commands/line_marks.h"

#include "documents/bookmarks.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>
#include <ScintillaMessages.h>
#include <ScintillaStructures.h>
#include <ScintillaTypes.h>

#include <algorithm>

// --- Version ------------------------------------------------------------
// line_marks.cpp 0.2.75

// --- Version history ----------------------------------------------------
// v0.2.75: Initial release

namespace chrono_text {

LineMarks *LineMarks::of(ScintillaEditBase *area)
{
    auto *own = area->findChild<LineMarks *>(Qt::FindDirectChildrenOnly);
    return own != nullptr ? own : new LineMarks(area);
}

LineMarks::LineMarks(ScintillaEditBase *area)
    : QObject(area)
    , m_area(area)
{
    connect(area, &ScintillaEditBase::notify, this, [this](const Scintilla::NotificationData *change) { follow(*change); });
}

void LineMarks::begin(MovedLines moved)
{
    const auto number = static_cast<Scintilla::uptr_t>(m_changes.size() * 2);
    m_held = takeMarks(moved.first, moved.oldCount);
    m_changes.push_back(std::move(moved));
    m_area->send(SCI_ADDUNDOACTION, number, UNDO_NONE);
}

void LineMarks::end()
{
    m_area->send(SCI_ADDUNDOACTION, static_cast<Scintilla::uptr_t>(m_changes.size() * 2 - 1), UNDO_NONE);
    setMarks(m_held, m_changes.back(), false);
}

void LineMarks::follow(const Scintilla::NotificationData &change)
{
    using Flags = Scintilla::ModificationFlags;
    if (change.nmhdr.code != Scintilla::Notification::Modified || !Scintilla::FlagSet(change.modificationType, Flags::Container))
        return;
    const auto place = static_cast<std::size_t>(change.token / 2);
    if (change.token < 0 || place >= m_changes.size())
        return;
    MovedLines &moved = m_changes[place];
    const bool isStart = change.token % 2 == 0;
    const bool isUndo = Scintilla::FlagSet(change.modificationType, Flags::Undo);
    if (isUndo != isStart)
        m_held = takeMarks(moved.first, isUndo ? static_cast<std::ptrdiff_t>(moved.lines.size()) : moved.oldCount);
    else
        setMarks(m_held, moved, isUndo);
}

std::vector<int> LineMarks::takeMarks(std::ptrdiff_t first, std::ptrdiff_t count)
{
    constexpr Scintilla::sptr_t mask = 1 << bookmarks::marker;
    std::vector<int> found;
    for (auto line = m_area->send(SCI_MARKERNEXT, static_cast<Scintilla::uptr_t>(first), mask); line >= 0 && line < first + count;
         line = m_area->send(SCI_MARKERNEXT, static_cast<Scintilla::uptr_t>(line + 1), mask)) {
        found.push_back(static_cast<int>(line - first));
        m_area->send(SCI_MARKERDELETE, static_cast<Scintilla::uptr_t>(line), bookmarks::marker);
    }
    return found;
}

void LineMarks::setMarks(const std::vector<int> &before, MovedLines &moved, bool isBack)
{
    if (before.empty() && (!isBack || moved.lost.empty()))
        return;
    std::vector<bool> hasMark(static_cast<std::size_t>(std::max<std::ptrdiff_t>(moved.oldCount, static_cast<std::ptrdiff_t>(moved.lines.size()))));
    for (const int line : before)
        hasMark[static_cast<std::size_t>(line)] = true;
    std::vector<bookmarks::Line> now;
    if (isBack) {
        for (std::size_t line = 0; line < moved.lines.size(); ++line) {
            if (hasMark[line] && moved.lines[line].from >= 0)
                now.push_back(moved.first + moved.lines[line].from);
        }
        for (const int line : moved.lost)
            now.push_back(moved.first + line);
    } else {
        std::vector<bool> isKept(hasMark.size());
        for (std::size_t line = 0; line < moved.lines.size(); ++line) {
            const MovedLines::Source source = moved.lines[line];
            bool isMarked = false;
            for (int old = source.from; old >= 0 && old <= source.last; ++old) {
                isMarked = isMarked || hasMark[static_cast<std::size_t>(old)];
                isKept[static_cast<std::size_t>(old)] = true;
            }
            if (isMarked)
                now.push_back(moved.first + static_cast<std::ptrdiff_t>(line));
        }
        moved.lost.clear();
        for (const int line : before) {
            if (!isKept[static_cast<std::size_t>(line)])
                moved.lost.push_back(line);
        }
    }
    bookmarks::add(m_area, now);
}

} // namespace chrono_text
