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

#include <functional>

#include <array>
#include <vector>

class QSplitter;
class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// tab_area.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v0.3.127: A tab dragged out of the window can go to another instance
// v0.2.83: Initial release

namespace chrono_text {

class DocumentTabBar;
class TabBoard;

// One row of tabs with the text of the current one below it. There are two beside each other when the user wants that; DocumentTabs has both.
// The documents and their text areas belong to others.
class TextStack;

class TabArea : public QWidget
{
    Q_OBJECT

public:
    explicit TabArea(QWidget *parent = nullptr);

    // Shows the document in a new tab, with this text area of it; -1 is the end of the row.
    void add(Document *document, ScintillaEditBase *textArea, int index = -1);
    // Takes the tab away; the document and its text area stay. The tab to its right becomes current, or else the one to its left.
    void remove(const Document *document);
    bool has(const Document *document) const;
    // Its text area here; null when it has no tab here.
    ScintillaEditBase *textAreaOf(const Document *document) const;
    // That of the current tab.
    ScintillaEditBase *textArea() const;
    // The state of the document changed.
    void showDocument(Document *document);
    // The commands work here: the bar on the active tab has its color.
    void setIsInUse(bool isInUse);
    int dropIndex(const QPoint &place) const;

    // In the order of the tabs, left to right.
    std::vector<Document *> documents() const;
    Document *current() const;
    void setCurrent(Document *document);
    int count() const;
    DocumentTabBar *tabBar() const;
    // Whether a document's tab may leave the window for another instance.
    void setMayLeave(const std::function<bool(const Document *)> &mayLeave);
    const TabSettings &settings() const { return m_settings; }
    void setSettings(const TabSettings &settings);
    void setTabBarShown(bool isShown);
    // The tabs in several rows or in a column; hidden while they are in one row.
    TabBoard *tabBoard() const { return m_board; }
    // At 100% scaling.
    int columnWidth() const { return m_columnWidth; }
    void setColumnWidth(int width);
    // Moves the tab to another place in the order.
    void move(Document *document, int index);
    void setColors(const std::array<QColor, Document::tabColors> &colors);
    // What stands in front of a document's name: the dot, the icon of its state, or nothing.
    QIcon iconOf(const Document *document) const;
    // The space around the text of every document, in the window's own background.
    void setBorder(int pixels);

signals:
    void currentChanged(chrono_text::Document *document);
    // The mouse was pressed on the tabs or beside them.
    void used();
    // On the tab that is current already.
    void currentPressed();
    // A tab was dragged away from the tabs and let go at this place on the screen.
    void letGo(chrono_text::Document *document, const QPoint &place);
    // Dragged out of the window: the drag to another instance runs, and is over when this returns.
    void draggedOut(chrono_text::Document *document);
    // A tab was moved.
    void arrangementChanged();
    // The tab's close button was clicked, or the tab double-clicked where that closes it.
    void closeRequested(chrono_text::Document *document);
    // Beside the tabs was double-clicked.
    void newRequested();
    // Right click or the menu key on a tab, which is the current one now.
    void menuAsked(const QPoint &place);
    // The mouse points at another tab, at this place on the screen; null for none.
    void pointedAt(chrono_text::Document *document, ScintillaEditBase *textArea, const QRect &place);
    void columnWidthChanged();

protected:
    // A switch between light and dark shows every tab's icons of the new mode.
    void changeEvent(QEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    int indexOf(const Document *document) const;
    Document *documentAt(int index) const;
    void showState(Document *document);
    void showStates();
    void arrange();
    QColor colorOf(int index) const;
    void showDot(int index, bool isShown);
    void showButtons();
    void showButtons(int index);

    DocumentTabBar *m_tabBar;
    TabBoard *m_board;
    QSplitter *m_splitter;  // the column of tabs and the text
    TextStack *m_stack;
    std::array<QColor, Document::tabColors> m_colors;
    bool m_isShown = true;
    int m_columnWidth = 200;
    TabSettings m_settings;
};

} // namespace chrono_text
