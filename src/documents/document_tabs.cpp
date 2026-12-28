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


#include "documents/document_tabs.h"

#include "documents/document_tab_bar.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "tabs/area_splitter.h"
#include "tabs/tab_area.h"

#include <ScintillaEditBase.h>

#include <QApplication>
#include <QPointer>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// document_tabs.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.0.133: Uses the Chrono C++ library
// v0.3.127: A tab dragged out of the window can go to another instance
// v0.2.92: Where a file is dropped; a text larger than 2 GB
// v0.2.83: Two areas of tabs; one area is TabArea
// v0.2.82: Rows, a column and no tabs; colors, the longest name, the pin of pinned tabs, and the menu of a tab
// v0.2.81: An eye for a tab that follows its file; setTabBarShown()
// v0.2.76: Comments, inserting, clipboard, On Selection, Paste Special and Read-Only
// v0.1.67: The dot for pending changes; only the active tab has room for its buttons
// v0.1.57: The other set of state icons
// v0.1.55: A file that cannot be reached shows as read-only
// v0.1.54: The settings of the tabs
// v0.0.40: The border around the text
// v0.0.38: The buttons of open tabs follow the UI scaling
// v0.0.27: The icons follow light and dark at once
// v0.0.20: The documentAdded signal
// v0.0.13: Tells when a tab is added, removed or moved
// v0.0.11: Initial release

namespace chrono_text {

DocumentTabs::DocumentTabs(QWidget *parent)
    : QWidget(parent)
    , m_splitter(new AreaSplitter(this))
    , m_areas{new TabArea, new TabArea}
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_splitter);
    m_splitter->setChildrenCollapsible(false);
    for (TabArea *area : m_areas) {
        m_splitter->addWidget(area);
        m_splitter->setStretchFactor(m_splitter->indexOf(area), 1);
        area->tabBar()->setTakesDrop([this, area](const QPoint &place) {
            const TabArea *other = m_areas.at(static_cast<std::size_t>(1 - areaOf(area)));
            return other->isVisible() && other->dropIndex(place) >= 0 && (area == m_areas[1] || area->count() > 1);
        });
        connect(area, &TabArea::currentChanged, this, [this, area](Document *document) {
            if (m_isQuiet)
                return;
            if (areaOf(area) == m_inUse)
                emit currentChanged(document);
            else
                emit otherChanged();
        });
        connect(area, &TabArea::used, this, [this, area] { useArea(areaOf(area)); });
        connect(area, &TabArea::currentPressed, this, [this] { emit chosen(current()); });
        connect(area, &TabArea::arrangementChanged, this, &DocumentTabs::arrangementChanged);
        connect(area, &TabArea::closeRequested, this, [this, area](Document *document) {
            if (isCloned(document))
                closeClone(document, areaOf(area));
            else
                emit closeRequested(document);
        });
        connect(area, &TabArea::newRequested, this, &DocumentTabs::newRequested);
        connect(area, &TabArea::draggedOut, this, [this, area](Document *document) { emit draggedOut(document, areaOf(area)); });
        connect(area, &TabArea::menuAsked, this, &DocumentTabs::menuAsked);
        connect(area, &TabArea::pointedAt, this, &DocumentTabs::pointedAt);
        connect(area, &TabArea::columnWidthChanged, this, [this, area] {
            m_areas.at(static_cast<std::size_t>(1 - areaOf(area)))->setColumnWidth(area->columnWidth());
            emit columnWidthChanged();
        });
        // Once the tab bar is done with the mouse.
        connect(area, &TabArea::letGo, this, [this, area](Document *document, const QPoint &place) {
            const int from = areaOf(area);
            const int index = m_areas.at(static_cast<std::size_t>(1 - from))->dropIndex(place);
            if (index >= 0 && (from == 1 || area->count() > 1))
                take(document, from, index);
        }, Qt::QueuedConnection);
    }
    m_areas[1]->hide();
    connect(m_splitter, &QSplitter::splitterMoved, this, [this] {
        m_share = m_splitter->shareOf(m_areas[0]);
        emit splitChanged();
    });
    connect(m_splitter, &AreaSplitter::equalAsked, this, [this] {
        setShare(0.5);
        emit splitChanged();
    });
    connect(m_splitter, &AreaSplitter::turnAsked, this, [this](int quarters) {
        setTurn(m_turn + quarters);
        emit splitChanged();
    });
    connect(qApp, &QApplication::focusChanged, this, [this](const QWidget *, const QWidget *now) {
        for (int area = 0; now != nullptr && isSplit() && area < 2; ++area) {
            if (m_areas.at(static_cast<std::size_t>(area))->isAncestorOf(now))
                useArea(area);
        }
    });
}

DocumentTabs::~DocumentTabs()
{
    disconnect(qApp, nullptr, this, nullptr);
    // The documents delete their text areas, which the areas would otherwise delete first.
    for (Document *document : documents())
        delete document;
}

Document *DocumentTabs::createDocument(bool isForLargeText)
{
    return new Document(this, this, isForLargeText);
}

int DocumentTabs::areaAt(const QPoint &place) const
{
    for (int area = 0; area < 2; ++area) {
        const TabArea *each = m_areas.at(static_cast<std::size_t>(area));
        if (each->isVisible() && each->count() > 0 && each->rect().contains(each->mapFromGlobal(place)))
            return area;
    }
    return -1;
}

void DocumentTabs::append(Document *document, int area)
{
    emit documentAdded(document);
    connect(document, &Document::stateChanged, this, [this, document] {
        for (TabArea *each : m_areas) {
            if (each->has(document))
                each->showDocument(document);
        }
        emit documentChanged(document);
    });
    const bool wasSplit = isSplit();
    m_areas.at(static_cast<std::size_t>(area < 0 ? m_inUse : area))->add(document, document->textArea());
    if (isSplit() != wasSplit)
        arrange();
    emit arrangementChanged();
}

void DocumentTabs::change(const std::function<void()> &run)
{
    const std::array<const ScintillaEditBase *, 2> before{textArea(Which::InUse), textArea(Which::Other)};
    const QWidget *focused = window()->focusWidget();
    const bool hadFocus = focused != nullptr && isAncestorOf(focused);
    m_isQuiet = true;
    run();
    if (m_areas[0]->count() == 0 && m_areas[1]->count() > 0) {
        std::swap(m_areas[0], m_areas[1]);
        m_inUse = 0;
    } else if (m_areas[1]->count() == 0) {
        m_inUse = 0;
    }
    arrange();
    showInUse();
    m_isQuiet = false;
    const std::array<const ScintillaEditBase *, 2> after{textArea(Which::InUse), textArea(Which::Other)};
    if (hadFocus && after[0] != nullptr)
        textArea(Which::InUse)->setFocus();
    if (after[0] != before[0] && current() != nullptr)
        emit currentChanged(current());
    if (after != before)
        emit otherChanged();
}

void DocumentTabs::remove(Document *document)
{
    emit closing(document, -1);
    change([this, document] {
        for (TabArea *area : m_areas)
            area->remove(document);
    });
    delete document;
    emit arrangementChanged();
}

// Every document that is in the area in use works with its text area there.
void DocumentTabs::showInUse()
{
    for (int area = 0; area < 2; ++area)
        m_areas.at(static_cast<std::size_t>(area))->setIsInUse(area == m_inUse);
    const TabArea *area = m_areas.at(static_cast<std::size_t>(m_inUse));
    for (Document *document : area->documents())
        document->useTextArea(area->textAreaOf(document));
}

void DocumentTabs::useArea(int area)
{
    if (area == m_inUse || m_areas.at(static_cast<std::size_t>(area))->count() == 0)
        return;
    const QWidget *focused = window()->focusWidget();
    const bool hadFocus = focused != nullptr && m_areas.at(static_cast<std::size_t>(m_inUse))->isAncestorOf(focused);
    m_inUse = area;
    showInUse();
    if (m_isAlone)
        arrange();
    if (hadFocus)
        textArea(Which::InUse)->setFocus();
    emit currentChanged(current());
    emit otherChanged();
}

void DocumentTabs::setCurrent(Document *document, int area)
{
    const auto has = [this, document](int each) { return m_areas.at(static_cast<std::size_t>(each))->has(document); };
    const int where = area >= 0 && has(area) ? area : has(m_inUse) ? m_inUse : 1 - m_inUse;
    if (!has(where))
        return;
    if (where == m_inUse) {
        m_areas.at(static_cast<std::size_t>(where))->setCurrent(document);
        emit chosen(document);
        return;
    }
    m_isQuiet = true;
    m_areas.at(static_cast<std::size_t>(where))->setCurrent(document);
    m_isQuiet = false;
    useArea(where);
    emit chosen(document);
}

std::vector<Document *> DocumentTabs::documents() const
{
    std::vector<Document *> all = m_areas[0]->documents();
    for (Document *document : m_areas[1]->documents()) {
        if (!m_areas[0]->has(document))
            all.push_back(document);
    }
    return all;
}

std::vector<Document *> DocumentTabs::documentsIn(int area) const
{
    return m_areas.at(static_cast<std::size_t>(area))->documents();
}

void DocumentTabs::setMayLeave(const std::function<bool(const Document *)> &mayLeave)
{
    for (TabArea *area : m_areas)
        area->setMayLeave(mayLeave);
}

int DocumentTabs::count() const
{
    return static_cast<int>(documents().size());
}

Document *DocumentTabs::current() const
{
    return currentIn(m_inUse);
}

Document *DocumentTabs::currentIn(int area) const
{
    return m_areas.at(static_cast<std::size_t>(area))->current();
}

bool DocumentTabs::isSplit() const
{
    return m_areas[1]->count() > 0;
}

ScintillaEditBase *DocumentTabs::textArea(Which which) const
{
    return textAreaIn(which == Which::InUse ? m_inUse : 1 - m_inUse);
}

ScintillaEditBase *DocumentTabs::textAreaIn(int area) const
{
    return m_areas.at(static_cast<std::size_t>(area))->textArea();
}

ScintillaEditBase *DocumentTabs::textAreaOf(const Document *document, int area) const
{
    return m_areas.at(static_cast<std::size_t>(area))->textAreaOf(document);
}

bool DocumentTabs::isCloned(const Document *document) const
{
    return m_areas[0]->has(document) && m_areas[1]->has(document);
}

bool DocumentTabs::mayMove() const
{
    return current() != nullptr && !isFixed(current()) && (m_inUse == 1 || m_areas[0]->count() > 1);
}

// The tab goes to the other area: with its text area, or, when the document has a tab there too, by closing this one.
void DocumentTabs::take(Document *document, int from, int index)
{
    TabArea *here = m_areas.at(static_cast<std::size_t>(from));
    TabArea *there = m_areas.at(static_cast<std::size_t>(1 - from));
    if (!here->has(document) || isFixed(document))
        return;
    change([&] {
        ScintillaEditBase *textArea = here->textAreaOf(document);
        here->remove(document);
        if (there->has(document))
            document->removeTextArea(textArea);
        else
            there->add(document, textArea, index);
        there->setCurrent(document);
        m_inUse = 1 - from;
    });
    emit arrangementChanged();
}

void DocumentTabs::moveToOther()
{
    if (mayMove())
        take(current(), m_inUse, -1);
}

void DocumentTabs::cloneToOther()
{
    Document *document = current();
    if (document == nullptr || isCloned(document) || isFixed(document))
        return;
    const int other = 1 - m_inUse;
    addClone(document);
    setCurrent(document, other);
}

void DocumentTabs::addClone(Document *document, int index)
{
    if (isCloned(document))
        return;
    TabArea *there = m_areas.at(m_areas[0]->has(document) ? 1 : 0);
    change([&] {
        ScintillaEditBase *textArea = document->addTextArea(this);
        document->useTextArea(textArea);
        emit documentAdded(document);
        there->add(document, textArea, index);
    });
    emit arrangementChanged();
}

DocumentTabs::Lists DocumentTabs::homeLists() const
{
    Lists home = m_home ? m_home() : lists();
    // A text that a comparison made itself is gone with it.
    for (std::vector<Document *> &row : home)
        std::erase_if(row, [](const Document *document) { return document->isTemporary(); });
    return home;
}

void DocumentTabs::setLists(const Lists &lists)
{
    const QPointer<Document> wasCurrent = current();
    change([&] {
        for (std::size_t area = 0; area < lists.size(); ++area) {
            TabArea *there = m_areas.at(area);
            TabArea *here = m_areas.at(1 - area);
            for (std::size_t index = 0; index < lists[area].size(); ++index) {
                Document *document = lists[area][index];
                if (!there->has(document)) {
                    ScintillaEditBase *textArea = here->textAreaOf(document);
                    here->remove(document);
                    there->add(document, textArea, static_cast<int>(index));
                }
                there->move(document, static_cast<int>(index));
            }
        }
        // The user goes on with the same text.
        if (wasCurrent != nullptr) {
            if (!m_areas.at(static_cast<std::size_t>(m_inUse))->has(wasCurrent))
                m_inUse = 1 - m_inUse;
            m_areas.at(static_cast<std::size_t>(m_inUse))->setCurrent(wasCurrent);
        }
    });
    emit arrangementChanged();
}

void DocumentTabs::showIn(Document *document, int area)
{
    m_areas.at(static_cast<std::size_t>(area))->setCurrent(document);
}

void DocumentTabs::closeClone(Document *document, int area)
{
    if (!isCloned(document))
        return;
    emit closing(document, area < 0 ? m_inUse : area);
    TabArea *here = m_areas.at(static_cast<std::size_t>(area < 0 ? m_inUse : area));
    ScintillaEditBase *closed = here->textAreaOf(document);
    change([&] { here->remove(document); });
    document->removeTextArea(closed);
    emit arrangementChanged();
}

void DocumentTabs::setTurn(int turn)
{
    constexpr int full = 4;
    m_turn = (turn % full + full) % full;
    arrange();
}

void DocumentTabs::setShare(double share)
{
    constexpr double least = 0.05;
    m_share = std::clamp(share, least, 1 - least);
    arrange();
}

void DocumentTabs::setAlone(bool isAlone)
{
    m_isAlone = isAlone;
    arrange();
    emit aloneChanged();
}

void DocumentTabs::arrange()
{
    const bool isSecondFirst = m_turn >= 2;
    m_splitter->setOrientation(m_turn % 2 == 0 ? Qt::Horizontal : Qt::Vertical);
    TabArea *front = m_areas.at(isSecondFirst ? 1 : 0);
    if (m_splitter->indexOf(front) != 0)
        m_splitter->insertWidget(0, front);
    const bool isBoth = isSplit() && !m_isAlone;
    const bool wasBoth = !m_areas[0]->isHidden() && !m_areas[1]->isHidden();
    // First the one that shows: the other can have the focus.
    m_areas.at(static_cast<std::size_t>(m_inUse))->show();
    m_areas.at(static_cast<std::size_t>(1 - m_inUse))->setVisible(isBoth);
    if (isBoth && (!wasBoth || m_splitter->shareOf(m_areas[0]) != m_share))
        m_splitter->setShareOf(m_areas[0], m_share);
}

void DocumentTabs::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    // Each keeps its part of the room.
    if (isSplit() && !m_isAlone)
        QTimer::singleShot(0, this, [this] { m_splitter->setShareOf(m_areas[0], m_share); });
}

DocumentTabBar *DocumentTabs::tabBar() const
{
    return m_areas.at(static_cast<std::size_t>(m_inUse))->tabBar();
}

TabBoard *DocumentTabs::tabBoard() const
{
    return m_areas.at(static_cast<std::size_t>(m_inUse))->tabBoard();
}

void DocumentTabs::setSettings(const TabSettings &settings)
{
    m_settings = settings;
    for (TabArea *area : m_areas)
        area->setSettings(settings);
}

void DocumentTabs::setTabBarShown(bool isShown)
{
    for (TabArea *area : m_areas)
        area->setTabBarShown(isShown);
}

int DocumentTabs::columnWidth() const
{
    return m_areas[0]->columnWidth();
}

void DocumentTabs::setColumnWidth(int width)
{
    for (TabArea *area : m_areas)
        area->setColumnWidth(width);
}

void DocumentTabs::move(Document *document, int index)
{
    m_areas.at(static_cast<std::size_t>(m_inUse))->move(document, index);
}

void DocumentTabs::setColors(const std::array<QColor, Document::tabColors> &colors)
{
    for (TabArea *area : m_areas)
        area->setColors(colors);
}

QIcon DocumentTabs::iconOf(const Document *document) const
{
    return m_areas[0]->iconOf(document);
}

void DocumentTabs::setBorder(int pixels)
{
    for (TabArea *area : m_areas)
        area->setBorder(pixels);
}

} // namespace chrono_text
