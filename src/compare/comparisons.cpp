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

#include "compare/comparisons.h"

#include "compare/compare_look.h"
#include "compare/compare_view.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "documents/line_gaps.h"
#include "documents/text_styler.h"

#include <ScintillaEditBase.h>

#include <QScopedValueRollback>
#include <QTimer>

#include <algorithm>

// --- Version ------------------------------------------------------------
// comparisons.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

Comparisons::Comparisons(DocumentTabs *tabs, FileCommands *files, TextStyler *styler, QObject *parent)
    : QObject(parent)
    , m_tabs(tabs)
    , m_files(files)
    , m_styler(styler)
{
    m_tabs->setHome([this] { return m_homes.back(m_tabs->lists()); });
    m_tabs->setFixed([this](const Document *document) { return of(document) != nullptr; });
    connect(m_tabs, &DocumentTabs::closing, this, &Comparisons::closed);
    connect(m_tabs, &DocumentTabs::currentChanged, this, &Comparisons::follow);
    connect(m_tabs, &DocumentTabs::otherChanged, this, &Comparisons::follow);
    connect(m_tabs, &DocumentTabs::arrangementChanged, this, &Comparisons::follow);
    connect(m_tabs, &DocumentTabs::chosen, this, [this](const Document *document) {
        if (!m_isBusy)
            show(of(document));
    });
    connect(m_styler, &TextStyler::themeChanged, this, &Comparisons::showLooks);
    connect(m_styler, &TextStyler::lookChanged, this, &Comparisons::showLooks);
    connect(m_tabs, &DocumentTabs::documentChanged, this, [this](const Document *document) {
        // Another name, or another language with other colors.
        if (of(document) != nullptr && !m_isBusy) {
            showLooks();
            showNotes();
        }
    });
}

Comparisons::~Comparisons()
{
    m_tabs->setHome({});
    m_tabs->setFixed({});
    disconnect(m_tabs, nullptr, this, nullptr);
    delete m_view;
}

Comparison *Comparisons::of(const Document *document) const
{
    const auto found = std::find_if(m_all.begin(), m_all.end(), [document](const Comparison *comparison) { return comparison->sideOf(document) >= 0; });
    return found == m_all.end() ? nullptr : *found;
}

Comparison *Comparisons::inView() const
{
    return m_view == nullptr ? nullptr : m_view->comparison();
}

void Comparisons::setFirst(Document *document)
{
    m_first = document;
    showNotes();
}

Comparison *Comparisons::start(Comparison::Kind kind, const std::array<Document *, 2> &documents, int oldArea)
{
    for (const Document *document : documents) {
        // An old text that was set as first stays for this one.
        if (Comparison *before = of(document); before != nullptr)
            finish(before, nullptr, documents);
    }
    Comparison *comparison = nullptr;
    {
        const QScopedValueRollback busy(m_isBusy, true);
        // The user goes on in the text that is current; an old text that only came for this one is not.
        Document *current = m_tabs->current() == documents[0] ? documents[0] : documents[1];
        const DocumentTabs::Lists home = m_tabs->homeLists();
        if (m_all.empty())
            m_homes.start(!home[1].empty());
        DocumentTabs::Lists lists = m_tabs->lists();
        for (const int side : {0, 1}) {
            Document *document = documents[static_cast<std::size_t>(side)];
            const auto area = static_cast<std::size_t>(side == 0 ? oldArea : 1 - oldArea);
            if (std::find(lists[area].begin(), lists[area].end(), document) != lists[area].end())
                continue;
            if (!document->isTemporary())
                m_homes.remember(document, home);
            std::erase(lists[1 - area], document);
            lists[area].push_back(document);
        }
        m_tabs->setLists(lists);
        m_tabs->showIn(documents[0], oldArea);
        m_tabs->showIn(documents[1], 1 - oldArea);
        m_tabs->setCurrent(current, current == documents[0] ? oldArea : 1 - oldArea);
        const std::array<ScintillaEditBase *, 2> areas{m_tabs->textAreaOf(documents[0], oldArea), m_tabs->textAreaOf(documents[1], 1 - oldArea)};
        comparison = new Comparison(kind, documents, areas, this);
        m_all.push_back(comparison);
        for (const std::size_t side : {std::size_t(0), std::size_t(1)})
            addLook(areas[side]);
        current->textArea()->setFocus();
    }
    const auto tell = [this, comparison] {
        showNotes();
        if (comparison == inView())
            emit inViewChanged();
    };
    connect(comparison, &Comparison::changed, this, tell);
    connect(comparison, &Comparison::outdated, this, tell);
    // A file that was saved is no other than the one on the disk any more.
    if (kind == Comparison::Kind::LastSave)
        connect(documents[1], &Document::saved, comparison, [comparison] { comparison->setBehind(true); });
    showNotes();
    follow();
    emit changed();
    return comparison;
}

void Comparisons::end(Comparison *comparison)
{
    finish(comparison, nullptr);
    follow();
    emit changed();
}

void Comparisons::endAll()
{
    while (!m_all.empty())
        finish(m_all.back(), nullptr);
    follow();
    emit changed();
}

// `closing`: a document that is about to go: of its comparison a temporary tab goes once that is done.
void Comparisons::finish(Comparison *comparison, const Document *closing, const std::array<Document *, 2> &staying)
{
    const QScopedValueRollback busy(m_isBusy, true);
    std::erase(m_all, comparison);
    if (inView() == comparison)
        delete m_view;
    std::array<QPointer<Document>, 2> documents;
    for (const int side : {0, 1}) {
        documents.at(static_cast<std::size_t>(side)) = comparison->document(side);
        if (comparison->area(side) != nullptr)
            removeLook(comparison->area(side));
    }
    delete comparison;
    // From an old text that closes the user goes back to the file it belongs to, not to a tab that happens to stand beside it.
    for (const std::size_t side : {std::size_t(0), std::size_t(1)}) {
        Document *own = documents[side];
        Document *other = documents[1 - side];
        const bool stays = std::find(staying.begin(), staying.end(), own) != staying.end();
        if (own != nullptr && own == m_tabs->current() && own->isTemporary() && !stays && other != nullptr && other != closing)
            m_tabs->setCurrent(other);
    }
    const DocumentTabs::Lists home = m_homes.back(m_tabs->lists());
    if (m_all.empty()) {
        m_tabs->setLists(home);
        m_homes.start(true);  // a second area is the user's own from here
    } else {
        // Only these two; the others are still compared.
        DocumentTabs::Lists lists = m_tabs->lists();
        TabHomes own = m_homes;
        own.start(true);
        for (const Comparison *other : m_all) {
            for (const int side : {0, 1})
                own.forget(other->document(side));
        }
        m_tabs->setLists(own.back(lists));
    }
    for (const QPointer<Document> &document : documents) {
        if (document == nullptr)
            continue;
        m_homes.forget(document);
        document->setTabNote({});
        if (!document->isTemporary() || document == closing || std::find(staying.begin(), staying.end(), document.data()) != staying.end())
            continue;
        if (closing == nullptr)
            m_files->closeMoved(document);
        else
            QTimer::singleShot(0, this, [this, document] {
                if (document != nullptr && document->isTemporary())
                    m_files->closeMoved(document);
            });
    }
}

void Comparisons::closed(Document *document, int area)
{
    if (document == m_first && area < 0)
        m_first = nullptr;
    if (area < 0)
        m_homes.forget(document);
    Comparison *comparison = of(document);
    if (comparison == nullptr || m_isBusy)
        return;
    const ScintillaEditBase *own = comparison->area(comparison->sideOf(document));
    if (area >= 0 && m_tabs->textAreaOf(document, area) != own)
        return;  // the tab in the other area, that isn't compared
    finish(comparison, document);
    emit changed();
}

void Comparisons::show(const Comparison *comparison)
{
    const int here = m_tabs->areaInUse();
    const ScintillaEditBase *active = m_tabs->textAreaIn(here);
    if (comparison == nullptr || active == nullptr || (comparison->area(0) != active && comparison->area(1) != active))
        return;
    m_shown = {};  // as if it was chosen just now
    follow();
}

// One tab of a pair that is chosen shows the other one too, and two that belong together are leveled. When the user only goes to the other area, for
// its text or for another tab there, everything stays that shows.
void Comparisons::follow()
{
    if (m_isBusy)
        return;
    const QScopedValueRollback busy(m_isBusy, true);
    const int here = m_tabs->areaInUse();
    const ScintillaEditBase *active = m_tabs->textAreaIn(here);
    const bool isChosen = m_shown[static_cast<std::size_t>(here)] != active;
    Comparison *shown = nullptr;
    for (Comparison *comparison : m_all) {
        for (const int side : {0, 1}) {
            if (active != nullptr && comparison->area(side) == active)
                shown = comparison;
        }
    }
    if (shown != nullptr) {
        const int other = shown->area(0) == active ? 1 : 0;
        if (isChosen && m_tabs->textAreaIn(1 - here) != shown->area(other) && m_tabs->textAreaOf(shown->document(other), 1 - here) != nullptr)
            m_tabs->showIn(shown->document(other), 1 - here);
        if (m_tabs->textAreaIn(1 - here) != shown->area(other))
            shown = nullptr;
    }
    m_shown = {m_tabs->textAreaIn(0), m_tabs->textAreaIn(1)};
    if (inView() == shown && (shown != nullptr || m_view == nullptr))
        return;
    delete m_view;
    if (shown != nullptr) {
        m_view = new CompareView(shown, this);
        connect(m_view, &CompareView::caretMoved, this, &Comparisons::inViewChanged);
        showLooks();
    }
    emit changed();
}

void Comparisons::showNotes()
{
    const QScopedValueRollback busy(m_isBusy, true);
    for (Document *document : m_tabs->documents()) {
        Document::TabNote note;
        if (const Comparison *comparison = of(document); comparison != nullptr) {
            if (const Document *other = comparison->document(1 - comparison->sideOf(document)); other != nullptr)
                note.hint = tr("Compared with \"%1\"").arg(other->displayName());
            if (comparison->isOutdated())
                note.hint += u'\n' + tr("Outdated");
        }
        if (document == m_first) {
            note.sign = QStringLiteral("[1]");
            note.hint = note.hint.isEmpty() ? tr("First to compare") : tr("First to compare") + u'\n' + note.hint;
        }
        document->setTabNote(note);
    }
}

void Comparisons::addLook(ScintillaEditBase *area)
{
    m_looks[area] = new CompareLook(area);
    showLooks();
}

void Comparisons::removeLook(ScintillaEditBase *area)
{
    delete m_looks[area];
    m_looks.erase(area);
    // The colors of the letters are those of the theme again.
    for (const Document *document : m_tabs->documents()) {
        const std::vector<ScintillaEditBase *> &areas = document->textAreas();
        if (std::find(areas.begin(), areas.end(), area) != areas.end())
            m_styler->showThemeAgain(document);
    }
    showLooks();  // of its other tab
}

void Comparisons::showLooks()
{
    const bool isHighContrast = m_styler->mode() == TextMode::HighContrastLight || m_styler->mode() == TextMode::HighContrastDark;
    for (const Comparison *comparison : m_all) {
        for (const int side : {0, 1}) {
            const auto found = m_looks.find(comparison->area(side));
            if (found == m_looks.end() || found->second == nullptr || comparison->document(side) == nullptr)
                continue;
            found->second->show(m_styler->theme(comparison->document(side)->shownLanguage()), isHighContrast);
            if (LineGaps *gaps = LineGaps::find(comparison->area(side)); gaps != nullptr)
                gaps->setColors(found->second->colors().space, found->second->colors().pattern);
        }
    }
}

} // namespace chrono_text
