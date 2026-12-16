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
#include <vector>

class QSplitter;
class QStackedWidget;

// --- Version ------------------------------------------------------------
// document_tabs.h 0.2.82

// --- Version history ----------------------------------------------------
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

class DocumentTabBar;
class TabBoard;

// The open documents: one tab each, above the text of the current one. It owns the documents.
class DocumentTabs : public QWidget
{
    Q_OBJECT

public:
    explicit DocumentTabs(QWidget *parent = nullptr);
    ~DocumentTabs() override;

    // A new document with its text area, not yet shown in a tab.
    Document *createDocument();
    // Shows the document in a new tab at the end of the row.
    void append(Document *document);
    // Closes the document's tab and deletes it; when it was current, the tab to its right becomes current, or else
    // the one to its left.
    void remove(Document *document);

    // In the order of the tabs, left to right.
    std::vector<Document *> documents() const;
    Document *current() const;
    void setCurrent(Document *document);
    int count() const;
    DocumentTabBar *tabBar() const;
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
    // A document's tab was added.
    void documentAdded(chrono_text::Document *document);
    void currentChanged(chrono_text::Document *document);
    // The name, path, pin or unsaved state of a document changed.
    void documentChanged(chrono_text::Document *document);
    // A tab was added, removed or moved.
    void arrangementChanged();
    // The tab's close button was clicked, or the tab double-clicked where that closes it.
    void closeRequested(chrono_text::Document *document);
    // Beside the tabs was double-clicked.
    void newRequested();
    // Right click or the menu key on a tab, which is the current one now.
    void menuAsked(const QPoint &place);
    // The mouse points at another tab, at this place on the screen; null for none.
    void pointedAt(chrono_text::Document *document, const QRect &place);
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
    QStackedWidget *m_stack;
    std::array<QColor, Document::tabColors> m_colors;
    bool m_isShown = true;
    int m_columnWidth = 200;
    TabSettings m_settings;
};

} // namespace chrono_text
