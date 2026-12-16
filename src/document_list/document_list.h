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

#include "document_list/chosen_tabs.h"

#include <QTreeWidget>

#include <array>
#include <optional>
#include <utility>
#include <vector>

class QSettings;

// --- Version ------------------------------------------------------------
// document_list.h 0.2.84

// --- Version history ----------------------------------------------------
// v0.2.84: Initial release

namespace chrono_text {

class TabCommands;

// The open files in a list: the sign of their state, name, extension and folder. Two areas of tabs stand below each other, with a line between them.
class DocumentList : public QTreeWidget
{
    Q_OBJECT

public:
    enum Column { Name, Extension, Folder, Columns };
    // `settings` may be null.
    DocumentList(const ChosenTabs::Parts &parts, TabCommands *commands, QSettings *settings);

    // The rows again, as soon as nothing else is going on.
    void refresh();
    // "Ext.", "Path" and "Group by View".
    QMenu *showHeadMenu(const QPoint &place);
    void showMenu(const QPoint &place);
    // The document of a row with its area; null for the line between.
    std::pair<Document *, int> tabOf(const QTreeWidgetItem *row) const;

signals:
    // A file was opened, or Esc was pressed: the keyboard goes back to the text.
    void left();

protected:
    void showEvent(QShowEvent *event) override;
    void changeEvent(QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    using Tab = std::pair<Document *, int>;

    void showHead();
    void showRows();
    QTreeWidgetItem *addRow(const Tab &tab);
    // In the order of the list.
    std::vector<Tab> sorted(std::vector<Tab> tabs) const;
    QString textOf(const Document *document, int column) const;
    void sortBy(int column);
    void openRow(const QTreeWidgetItem *row);
    std::vector<Tab> chosen() const;
    void chooseCurrent();
    void keepWidths() const;

    ChosenTabs::Parts m_parts;
    TabCommands *m_commands;
    QSettings *m_settings;
    bool m_hasExtension = true;
    bool m_hasFolder = true;
    bool m_isGrouped = true;
    int m_sortedBy = -1;  // none: in the order of the tabs
    Qt::SortOrder m_order = Qt::AscendingOrder;
    bool m_waits = false;
    bool m_isShowing = false;
    ChosenTabs::Tabs m_rows;  // the tab of each row but the line; a row stays for a moment after its document closed
    Tab m_shownCurrent{nullptr, 0};  // the current tab when the rows were made; a command for several tabs can go through them and back
    std::optional<Tab> m_middle;  // the row the middle button went down on
};

} // namespace chrono_text
