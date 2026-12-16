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

#include <QObject>
#include <QPointer>

#include <vector>

class QKeyEvent;
class QTreeWidget;
class QWidget;

// --- Version ------------------------------------------------------------
// tab_switcher.h 0.2.82

// --- Version history ----------------------------------------------------
// v0.2.82: Initial release

namespace chrono_text {

class Document;
class DocumentTabs;

// Ctrl+Tab and Ctrl+Shift+Tab in the main window: to another tab at once, or with a list that stays as long as Ctrl is held. The order stays
// the same until Ctrl is let go.
class TabSwitcher : public QObject
{
    Q_OBJECT

public:
    TabSwitcher(DocumentTabs *tabs, QWidget *window, QObject *parent);

    // Hidden when there is none.
    QTreeWidget *list() const { return m_list; }

signals:
    void started();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    bool takeKey(const QKeyEvent &key);
    void step(int by);
    void choose(int place);
    // Ctrl was let go, or the mouse chose.
    void finish(bool isTaken);
    void showList();
    std::vector<Document *> order() const;

    DocumentTabs *m_tabs;
    QWidget *m_window;
    QTreeWidget *m_list;
    std::vector<QPointer<Document>> m_recent;  // the one used last first; a tab that wasn't used since the start is not in it
    std::vector<QPointer<Document>> m_order;   // while Ctrl is held
    int m_place = 0;
};

} // namespace chrono_text
