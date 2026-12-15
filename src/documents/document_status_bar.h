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

#include "shared/localization/c_localization.h"

#include <QObject>
#include <QPointer>
#include <QStringList>

class QStatusBar;

// --- Version ------------------------------------------------------------
// document_status_bar.h 0.1.43

// --- Version history ----------------------------------------------------
// v0.1.43: Its numbers follow the Localization settings
// v0.0.41: Follows a change of language; the short form of the encoding
// v0.0.39: The sections never overlap; their short forms
// v0.0.16: The language's long name
// v0.0.15: Initial release

namespace chrono_text {

class Document;
class DocumentTabs;
class StatusBarSections;

// The six fields of the status bar for the current tab (description 02a section 12), left to right: the language,
// the length and lines, the position or selection, the line endings, the encoding, and INS or OVR.
class DocumentStatusBar : public QObject
{
    Q_OBJECT

public:
    DocumentStatusBar(QStatusBar *statusBar, DocumentTabs *tabs);

    // How its numbers are written; shown at once. At the start, as the computer writes them.
    void setLocalization(const CLocalization &localization);

    // The fields' whole texts, left to right, whatever form is on screen.
    QStringList fieldTexts() const;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void follow(Document *document);
    QString number(qint64 value) const;
    void showAll();
    void showLanguage();
    void showSize();
    void showPosition();
    void showLineEnding();
    void showEncoding();
    void showTypingMode();

    DocumentTabs *m_tabs;
    QPointer<Document> m_document;
    StatusBarSections *m_sections;
    CLocalization m_localization;
};

} // namespace chrono_text
