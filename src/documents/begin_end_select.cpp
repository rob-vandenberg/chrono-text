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

#include "documents/begin_end_select.h"

#include "documents/document.h"
#include "documents/document_tabs.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>

#include <algorithm>

// --- Version ------------------------------------------------------------
// begin_end_select.cpp 0.0.25

// --- Version history ----------------------------------------------------
// v0.0.25: Initial release

namespace chrono_text {

BeginEndSelect::BeginEndSelect(DocumentTabs *tabs, QAction *stream, QAction *column, QObject *parent)
    : QObject(parent)
    , m_tabs(tabs)
    , m_stream(stream)
    , m_column(column)
{
    m_stream->setCheckable(true);
    m_column->setCheckable(true);
    connect(m_tabs, &DocumentTabs::currentChanged, this, &BeginEndSelect::showState);
    connect(m_tabs, &DocumentTabs::arrangementChanged, this, &BeginEndSelect::forgetClosed);
    showState();
}

void BeginEndSelect::use(bool column)
{
    Document *document = m_tabs->current();
    if (document == nullptr)
        return;
    ScintillaEditBase *area = document->textArea();
    const auto main = static_cast<Scintilla::uptr_t>(area->send(SCI_GETMAINSELECTION));
    const long long caret = area->send(SCI_GETSELECTIONNCARET, main);
    const long long caretSpace = area->send(SCI_GETSELECTIONNCARETVIRTUALSPACE, main);
    const auto found = m_starts.find(document);
    if (found == m_starts.end()) {
        m_starts[document] = {caret, caretSpace, column};
    } else if (found->second.column == column) {
        // The text may have become shorter since the start was marked.
        const long long start = std::min<long long>(found->second.position, area->send(SCI_GETLENGTH));
        if (column) {
            area->send(SCI_SETRECTANGULARSELECTIONANCHOR, static_cast<Scintilla::uptr_t>(start));
            area->send(SCI_SETRECTANGULARSELECTIONANCHORVIRTUALSPACE, static_cast<Scintilla::uptr_t>(found->second.virtualSpace));
            area->send(SCI_SETRECTANGULARSELECTIONCARET, static_cast<Scintilla::uptr_t>(caret));
            area->send(SCI_SETRECTANGULARSELECTIONCARETVIRTUALSPACE, static_cast<Scintilla::uptr_t>(caretSpace));
        } else {
            area->send(SCI_SETSELECTION, static_cast<Scintilla::uptr_t>(caret), start);
        }
        m_starts.erase(found);
    }
    showState();
}

void BeginEndSelect::showState()
{
    const Document *document = m_tabs->current();
    const auto found = m_starts.find(document);
    const bool started = found != m_starts.end();
    m_stream->setChecked(started && !found->second.column);
    m_column->setChecked(started && found->second.column);
    m_stream->setEnabled(document != nullptr && (!started || !found->second.column));
    m_column->setEnabled(document != nullptr && (!started || found->second.column));
}

void BeginEndSelect::forgetClosed()
{
    const auto open = m_tabs->documents();
    for (auto entry = m_starts.begin(); entry != m_starts.end();) {
        if (std::find(open.begin(), open.end(), entry->first) == open.end())
            entry = m_starts.erase(entry);
        else
            ++entry;
    }
    showState();
}

} // namespace chrono_text
