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

// --- Version ------------------------------------------------------------
// begin_end_select.h 0.0.25

// --- Version history ----------------------------------------------------
// v0.0.25: Initial release

namespace chrono_text {

class Document;
class DocumentTabs;

// Edit › Begin/End Select and Begin/End Select in Column Mode: the first use marks the start at the caret and checks
// the item, the second selects from the start to the caret (a stream or a column) and unchecks it. While one is
// started, the other is greyed out. Each tab keeps its own start.
class BeginEndSelect : public QObject
{
    Q_OBJECT

public:
    BeginEndSelect(DocumentTabs *tabs, QAction *stream, QAction *column, QObject *parent = nullptr);

    void use(bool column);

private:
    struct Start {
        long long position;
        long long virtualSpace;
        bool column;
    };

    void showState();
    void forgetClosed();

    DocumentTabs *m_tabs;
    QAction *m_stream;
    QAction *m_column;
    std::map<const Document *, Start> m_starts;
};

} // namespace chrono_text
