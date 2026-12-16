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

class QListWidget;
class QMenu;

// --- Version ------------------------------------------------------------
// clipboard_panel.h 0.2.78

// --- Version history ----------------------------------------------------
// v0.2.78: Initial release

namespace chrono_text {

class ClipboardHistory;
class DocumentTabs;

// Edit › Clipboard History: one line for each text that was copied or cut.
class ClipboardPanel : public DockPanel
{
    Q_OBJECT

public:
    // `paste`: puts a text in at the caret.
    ClipboardPanel(ClipboardHistory *history, DocumentTabs *tabs, std::function<void(const QByteArray &)> paste, QSettings *settings, QMainWindow *window);

    QListWidget *list() const { return m_list; }
    QMenu *showMenu(const QPoint &place);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void showTexts();
    void pasteRow(int row);
    void copyRow(int row) const;

    ClipboardHistory *m_history;
    DocumentTabs *m_tabs;
    std::function<void(const QByteArray &)> m_paste;
    QListWidget *m_list;
};

} // namespace chrono_text
