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
#include <QStringList>

#include <array>

class QLabel;
class QStatusBar;

// --- Version ------------------------------------------------------------
// document_status_bar.h 0.0.15

// --- Version history ----------------------------------------------------
// v0.0.15: Initial release

namespace chrono_text {

class Document;
class DocumentTabs;

// The six fields of the status bar for the current tab (description 02a section 12), left to right: the language,
// the length and lines, the position or selection, the line endings, the encoding, and INS or OVR.
class DocumentStatusBar : public QObject
{
    Q_OBJECT

public:
    DocumentStatusBar(QStatusBar *statusBar, DocumentTabs *tabs);

    // The fields' texts, left to right.
    QStringList fieldTexts() const;
    // The language field; the languages fill it in later.
    void setLanguageName(const QString &name);

private:
    void follow(Document *document);
    void showAll();
    void showSize();
    void showPosition();
    void showLineEnding();
    void showEncoding();
    void showTypingMode();

    DocumentTabs *m_tabs;
    QPointer<Document> m_document;
    std::array<QLabel *, 6> m_fields{};
};

} // namespace chrono_text
