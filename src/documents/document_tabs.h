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

#include "documents/document.h"
#include "documents/tab_settings.h"

#include <QColor>
#include <QIcon>
#include <QWidget>

#include <array>
#include <functional>
#include <vector>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// document_tabs.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v0.3.127: A tab dragged out of the window can go to another instance
// v0.2.92: Where a file is dropped; a text larger than 2 GB
// v0.2.83: Two areas of tabs; one area is TabArea
// v0.2.82: Rows, a column and no tabs; colors, the menu of a tab, and what moves them
// v0.2.81: setTabBarShown(), for the modes with only the text
// v0.1.67: The dot for pending changes; only the active tab has room for its buttons
// v0.1.54: The settings of the tabs
// v0.0.40: The border around the text
// v0.0.27: The icons follow light and dark at once
// v0.0.20: The documentAdded signal
// v0.0.13: The signal arrangementChanged
// v0.0.11: Initial release

namespace chrono_text {

class AreaSplitter;
class DocumentTabBar;
class TabArea;
class TabBoard;

// The open documents, in one area of tabs or in two beside each other. It owns the documents. A document can have a tab in both areas: then it has
// two text areas with the same text. The commands work on the area in use, the one that had the focus last.
class DocumentTabs : public QWidget
{
    Q_OBJECT

public:
    enum class Which { InUse, Other };

    explicit DocumentTabs(QWidget *parent = nullptr);
    ~DocumentTabs() override;

    // A new document with its text area, not yet shown in a tab.
    // `isForLargeText`: its text can be larger than 2 GB.
    Document *createDocument(bool isForLargeText = false);
    // Shows the document in a new tab at the end of the row of the area in use, or of this one: 0 the first, 1 the second.
    void append(Document *document, int area = -1);
    // Closes the document's tabs and deletes it; when it was current, the tab to its right becomes current, or else
    // the one to its left.
    void remove(Document *document);

    // Every open document once: those of the first area, in the order of its tabs, then those that are only in the second.
    std::vector<Document *> documents() const;
    // Those with a tab in an area, in the order of its tabs.
    std::vector<Document *> documentsIn(int area) const;
    // Those of the area in use.
    std::vector<Document *> documentsHere() const { return documentsIn(m_inUse); }
    Document *current() const;
    Document *currentIn(int area) const;
    // Without an area: that in use when the document has a tab there, else the other one, which is in use then.
    void setCurrent(Document *document, int area = -1);
    int count() const;

    // Whether there are two areas.
    bool isSplit() const;
    int areaInUse() const { return m_inUse; }
    void useArea(int area);
    // The area at this place on the screen; -1 when there is none.
    int areaAt(const QPoint &place) const;
    // The text area that shows in an area; null when there is none.
    ScintillaEditBase *textArea(Which which) const;
    ScintillaEditBase *textAreaIn(int area) const;
    // That of a document; null when it has no tab there.
    ScintillaEditBase *textAreaOf(const Document *document, int area) const;
    bool isCloned(const Document *document) const;
    // The last tab of the first area can't go away.
    bool mayMove() const;
    // The current tab goes to the other area, or is there too.
    void moveToOther();
    void cloneToOther();
    // The document gets a tab in the area that doesn't have it yet; the area in use stays.
    void addClone(Document *document, int index = -1);
    // Gives both areas these tabs, in this order: a document that isn't there yet comes from the other area with its text area. Every open document is in
    // one of the lists.
    using Lists = std::array<std::vector<Document *>, 2>;
    void setLists(const Lists &lists);
    Lists lists() const { return {documentsIn(0), documentsIn(1)}; }
    // Shows a document that has a tab in that area; the area in use stays.
    void showIn(Document *document, int area);
    // Where the tabs stand by the user's own choice, while a comparison has some of them elsewhere: what a session keeps.
    void setHome(const std::function<Lists()> &home) { m_home = home; }
    Lists homeLists() const;
    // A document whose tab stays in its area, because it is compared.
    void setFixed(const std::function<bool(const Document *)> &isFixed) { m_isFixed = isFixed; }
    bool isFixed(const Document *document) const { return m_isFixed && m_isFixed(document); }
    // Closes one tab of a document that has two. Without an area: that in use.
    void closeClone(Document *document, int area = -1);
    // Whether a document's tab may be dragged out of the window to another instance.
    void setMayLeave(const std::function<bool(const Document *)> &mayLeave);

    // How the areas stand: each turn is a quarter to the right, from the first at the left of the second.
    int turn() const { return m_turn; }
    void setTurn(int turn);
    // The part of the room that the first area has.
    double share() const { return m_share; }
    void setShare(double share);
    // Only the area in use shows.
    void setAlone(bool isAlone);
    bool isAlone() const { return m_isAlone; }
    // Those of the area in use.
    DocumentTabBar *tabBar() const;
    // The tabs in several rows or in a column; hidden while they are in one row.
    TabBoard *tabBoard() const;
    const TabSettings &settings() const { return m_settings; }
    void setSettings(const TabSettings &settings);
    void setTabBarShown(bool isShown);
    // At 100% scaling.
    int columnWidth() const;
    void setColumnWidth(int width);
    // Moves the tab to another place in the order of the area in use.
    void move(Document *document, int index);
    void setColors(const std::array<QColor, Document::tabColors> &colors);
    // What stands in front of a document's name: the dot, the icon of its state, or nothing.
    QIcon iconOf(const Document *document) const;
    // The space around the text of every document, in the window's own background.
    void setBorder(int pixels);

signals:
    // A document got a text area, which is its textArea() now: the first one before its tab is there, and one more when it is cloned.
    void documentAdded(chrono_text::Document *document);
    // Another document is current, or another text area: the same document can be in both areas.
    void currentChanged(chrono_text::Document *document);
    // The user or a command chose this document, also when it was the current one of its area already.
    void chosen(chrono_text::Document *document);
    // The area that isn't in use came, went or shows another text.
    void otherChanged();
    // The name, path, pin, color or unsaved state of a document changed.
    void documentChanged(chrono_text::Document *document);
    // A document is about to close, or its tab in one area is; -1 is every area.
    void closing(chrono_text::Document *document, int area);
    // A tab was added, removed or moved.
    void arrangementChanged();
    // The tab was dragged out of the window, from this area: the drag to another instance runs, and is over when this returns.
    void draggedOut(chrono_text::Document *document, int area);
    // The tab's close button was clicked, or the tab double-clicked where that closes it. It is the only tab of the document.
    void closeRequested(chrono_text::Document *document);
    // Beside the tabs was double-clicked.
    void newRequested();
    // Right click or the menu key on a tab, which is the current one now.
    void menuAsked(const QPoint &place);
    // The mouse points at another tab than the active one, at this place on the screen; null for none.
    void pointedAt(chrono_text::Document *document, ScintillaEditBase *textArea, const QRect &place);
    void columnWidthChanged();
    void aloneChanged();
    // The user changed how the areas stand.
    void splitChanged();

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    // Runs a change of the tabs as one: what it means for the tab in use is told once, after it.
    void change(const std::function<void()> &run);
    void arrange();
    void showInUse();
    void take(Document *document, int from, int index);
    int areaOf(const TabArea *area) const { return area == m_areas[0] ? 0 : 1; }

    AreaSplitter *m_splitter;
    std::array<TabArea *, 2> m_areas;  // the first one, which always has a tab, and the second
    int m_inUse = 0;
    int m_turn = 0;
    double m_share = 0.5;
    bool m_isAlone = false;
    bool m_isQuiet = false;
    std::function<Lists()> m_home;
    std::function<bool(const Document *)> m_isFixed;
    TabSettings m_settings;
};

} // namespace chrono_text
