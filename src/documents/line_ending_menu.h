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

#include <map>

class QAction;
class QMenu;
class QMenuBar;

// --- Version ------------------------------------------------------------
// line_ending_menu.h 0.1.46

// --- Version history ----------------------------------------------------
// v0.1.46: Gives its menu
// v0.0.23: Initial release

namespace chrono_text {

class Document;
class DocumentTabs;

// Edit › EOL Conversion: its three items convert every line ending in the current tab. The item of the tab's own
// line ending is greyed out.
class LineEndingMenu : public QObject
{
    Q_OBJECT

public:
    LineEndingMenu(QMenuBar *menuBar, DocumentTabs *tabs);

    // The submenu EOL Conversion itself; null when there is none.
    QMenu *menu() const { return m_menu; }
    // The item that converts to `mode` (SC_EOL_CRLF, SC_EOL_LF or SC_EOL_CR); null when there is none.
    QAction *convertAction(int mode) const;

    // Converts every line ending in `document` to `mode` as one undo step, and Enter inserts `mode` from then on.
    // A read-only document is left as it is.
    static void convert(Document *document, int mode);

private:
    void showEnabled();

    DocumentTabs *m_tabs;
    QMenu *m_menu = nullptr;
    std::map<int, QAction *> m_convert;
};

} // namespace chrono_text
