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

#include "panels/dock_panel.h"

#include <functional>

class QTreeWidget;
class QTreeWidgetItem;

// --- Version ------------------------------------------------------------
// character_panel.h 0.2.78

// --- Version history ----------------------------------------------------
// v0.2.78: Initial release

namespace chrono_text {

class DocumentTabs;

// Edit › Character Panel: the 256 values of a byte with their characters and how HTML writes them.
class CharacterPanel : public DockPanel
{
    Q_OBJECT

public:
    // `insert`: puts a text in at the caret.
    CharacterPanel(DocumentTabs *tabs, std::function<void(const QByteArray &)> insert, QSettings *settings, QMainWindow *window);

    QTreeWidget *list() const { return m_list; }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void showCharacters();
    void insertAt(const QTreeWidgetItem *row, int column);

    DocumentTabs *m_tabs;
    std::function<void(const QByteArray &)> m_insert;
    QTreeWidget *m_list;
    QString m_encoding;  // whose characters are shown
};

} // namespace chrono_text
