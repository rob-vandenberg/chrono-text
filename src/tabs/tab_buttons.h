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

#include <QWidget>

class QAction;
class QMenu;
class QToolButton;

// --- Version ------------------------------------------------------------
// tab_buttons.h 0.2.88

// --- Version history ----------------------------------------------------
// v0.2.88: Initial release

namespace chrono_text {

class DocumentTabs;

// The buttons at the right end of the menu bar: a new tab, the list of the open files, and closing the tab. They never take the keyboard.
class TabButtons : public QWidget
{
    Q_OBJECT

public:
    TabButtons(DocumentTabs *tabs, QAction *newItem, QAction *closeItem);

    QToolButton *newButton() const { return m_new; }
    QToolButton *listButton() const { return m_list; }
    QToolButton *closeButton() const { return m_close; }

protected:
    void changeEvent(QEvent *event) override;

private:
    void showIcons();
    void showList();

    DocumentTabs *m_tabs;
    QToolButton *m_new;
    QToolButton *m_list;
    QToolButton *m_close;
};

} // namespace chrono_text
