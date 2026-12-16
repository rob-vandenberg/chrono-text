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

#include <QFrame>
#include <QPointer>
#include <QRect>

#include <ScintillaEditBase.h>

class QLabel;
class QTimer;

// --- Version ------------------------------------------------------------
// tab_preview.h 0.2.83

// --- Version history ----------------------------------------------------
// v0.2.83: Two areas of tabs
// v0.2.82: Initial release

namespace chrono_text {

class Document;
class DocumentTabs;

// A small picture of the text of the tab the mouse points at, with the file's path, after a moment. It lies on the main window and takes no click.
class TabPreview : public QFrame
{
    Q_OBJECT

public:
    TabPreview(DocumentTabs *tabs, QWidget *window);

    // Hides it, until the mouse points at another tab.
    void leave() { point(nullptr, {}); }

private:
    void point(Document *document, const QRect &place, ScintillaEditBase *textArea = nullptr);
    void showPicture();

    DocumentTabs *m_tabs;
    QLabel *m_picture;
    QLabel *m_path;
    QTimer *m_moment;
    QPointer<Document> m_document;
    QPointer<ScintillaEditBase> m_textArea;
    QRect m_place;  // of the tab, on the screen
};

} // namespace chrono_text
