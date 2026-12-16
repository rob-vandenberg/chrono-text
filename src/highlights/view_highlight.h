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

#pragma once

#include "documents/document_tabs.h"
#include "search/text_search.h"

#include <ScintillaEditBase.h>

#include <QObject>
#include <QPointer>
#include <QTimer>

#include <vector>

// --- Version ------------------------------------------------------------
// view_highlight.h 0.2.83

// --- Version history ----------------------------------------------------
// v0.2.83: The area of tabs that is not in use
// v0.2.71: Initial release

namespace chrono_text {

class Document;
class TextStyler;

// Something that lights up in the tab that shows in an area, brought up to date shortly after the text, the caret or the view changed.
class ViewHighlight : public QObject
{
    Q_OBJECT

public:
    ViewHighlight(DocumentTabs *tabs, TextStyler *styler, QObject *parent, DocumentTabs::Which which = DocumentTabs::Which::InUse);

protected:
    // Shows what belongs to the text of now; `area()` is there.
    virtual void update() = 0;
    // area() is another one now.
    virtual void arrive() {}
    // Another text area from now on, or none: what was shown in `area()` must go.
    virtual void leave() = 0;
    // The text of area() changed: where something was shown says nothing any more.
    virtual void forget() = 0;

    ScintillaEditBase *area() const { return m_area; }
    Document *document() const;
    // This indicator shows nothing in area() any more; the other area can show the same text with it.
    void hide(int indicator) const;
    const TextStyler &styler() const { return *m_styler; }
    void soon();
    // Takes an indicator away, or puts it on these parts alone.
    void mark(int indicator, const std::vector<text_search::Range> &parts) const;

    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void follow(ScintillaEditBase *area);

    DocumentTabs *m_tabs;
    DocumentTabs::Which m_which;
    TextStyler *m_styler;
    QPointer<ScintillaEditBase> m_area;
    QTimer m_soon;
};

} // namespace chrono_text
