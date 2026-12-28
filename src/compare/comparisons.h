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

#include "compare/compare_view.h"
#include "compare/comparison.h"
#include "compare/tab_homes.h"

#include <QObject>
#include <QPointer>

#include <array>
#include <map>
#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// comparisons.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

class CompareLook;

class DocumentTabs;
class FileCommands;
class TextStyler;

// The comparisons that are there now. Each has its two texts in the two areas of tabs, and gives the tabs back when it ends.
class Comparisons : public QObject
{
    Q_OBJECT

public:
    Comparisons(DocumentTabs *tabs, FileCommands *files, TextStyler *styler, QObject *parent);
    ~Comparisons() override;

    // Brings the two into view beside each other; a comparison that one of them was in ends first. `oldArea`: where the old one goes.
    Comparison *start(Comparison::Kind kind, const std::array<Document *, 2> &documents, int oldArea);
    // Its tabs go back to where they were, and a temporary one closes.
    void end(Comparison *comparison);
    void endAll();
    // Brings the other text into view beside the one of the two that is current.
    void show(const Comparison *comparison);
    const std::vector<Comparison *> &all() const { return m_all; }
    // That with this document; null when there is none.
    Comparison *of(const Document *document) const;
    // The one whose two texts show now, and how; null when there is none.
    Comparison *inView() const;
    CompareView *view() const { return m_view; }

    // The file that was set as first.
    Document *first() const { return m_first; }
    void setFirst(Document *document);

signals:
    // Another one is in view, or none, or one came or ended.
    void changed();
    // The lines or the counts of the one in view, or whether it is outdated.
    void inViewChanged();

private:
    void closed(Document *document, int area);
    void finish(Comparison *comparison, const Document *closing, const std::array<Document *, 2> &staying = {});
    void follow();
    void showNotes();
    void addLook(ScintillaEditBase *area);
    void removeLook(ScintillaEditBase *area);
    void showLooks();

    DocumentTabs *m_tabs;
    FileCommands *m_files;
    TextStyler *m_styler;
    std::vector<Comparison *> m_all;
    TabHomes m_homes;
    QPointer<CompareView> m_view;
    QPointer<Document> m_first;
    std::map<ScintillaEditBase *, QPointer<CompareLook>> m_looks;
    std::array<const ScintillaEditBase *, 2> m_shown{};  // what each area showed when this looked last
    bool m_isBusy = false;
};

} // namespace chrono_text
