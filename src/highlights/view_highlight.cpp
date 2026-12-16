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

#include "highlights/view_highlight.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/text_styler.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QEvent>

// --- Version ------------------------------------------------------------
// view_highlight.cpp 0.2.71

// --- Version history ----------------------------------------------------
// v0.2.71: Initial release

namespace chrono_text {

ViewHighlight::ViewHighlight(DocumentTabs *tabs, TextStyler *styler, QObject *parent)
    : QObject(parent)
    , m_tabs(tabs)
    , m_styler(styler)
{
    constexpr int shortly = 100;  // milliseconds after the last change
    m_soon.setSingleShot(true);
    m_soon.setInterval(shortly);
    connect(&m_soon, &QTimer::timeout, this, [this] {
        if (m_area != nullptr)
            update();
    });
    connect(m_tabs, &DocumentTabs::currentChanged, this, [this](Document *document) {
        follow(document == nullptr ? nullptr : document->textArea());
        forget();  // the text area of before can be gone already: then leave() was not called
    });
    connect(m_tabs, &DocumentTabs::documentChanged, this, [this](Document *document) {
        if (document == m_tabs->current())
            soon();  // its language can be another
    });
    connect(m_styler, &TextStyler::themeChanged, this, &ViewHighlight::soon);
    follow(m_tabs->current() == nullptr ? nullptr : m_tabs->current()->textArea());
}

Document *ViewHighlight::document() const
{
    return m_tabs->current();
}

void ViewHighlight::soon()
{
    m_soon.start();
}

void ViewHighlight::follow(ScintillaEditBase *area)
{
    if (m_area != nullptr && m_area != area) {
        leave();
        disconnect(m_area, nullptr, this, nullptr);
        m_area->removeEventFilter(this);
    }
    const bool isNew = m_area != area;
    m_area = area;
    if (m_area == nullptr)
        return;
    if (isNew) {
        connect(m_area, &ScintillaEditBase::updateUi, &m_soon, qOverload<>(&QTimer::start));
        connect(m_area, &ScintillaEditBase::zoom, &m_soon, qOverload<>(&QTimer::start));
        connect(m_area, &ScintillaEditBase::modified, this, [this](Scintilla::ModificationFlags type) {
            if (Scintilla::FlagSet(type, Scintilla::ModificationFlags::InsertText | Scintilla::ModificationFlags::DeleteText))
                forget();
        });
        m_area->installEventFilter(this);
    }
    soon();
}

bool ViewHighlight::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::Resize)
        soon();
    return QObject::eventFilter(watched, event);
}

void ViewHighlight::mark(int indicator, const std::vector<text_search::Range> &parts) const
{
    m_area->send(SCI_SETINDICATORCURRENT, static_cast<Scintilla::uptr_t>(indicator));
    m_area->send(SCI_INDICATORCLEARRANGE, 0, m_area->send(SCI_GETLENGTH));
    for (const text_search::Range &part : parts)
        m_area->send(SCI_INDICATORFILLRANGE, static_cast<Scintilla::uptr_t>(part.start), part.end - part.start);
}

} // namespace chrono_text
