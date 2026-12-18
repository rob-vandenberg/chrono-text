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

#include "documents/status_bar_sections.h"
#include "chrono/regional_formats/c_regional_formats.h"

#include <QObject>
#include <QPointer>
#include <QStringList>

#include <array>

class ScintillaEditBase;
class QMenu;
class QSettings;
class QStatusBar;

// --- Version ------------------------------------------------------------
// document_status_bar.h 1.0.139

// --- Version history ----------------------------------------------------
// v1.0.139: Localization is called Regional Formats
// v1.0.133: Uses the Chrono C++ library
// v0.2.109: Says that a macro runs
// v0.2.106: Says that a macro is recorded
// v0.2.83: Documents with two text areas
// v0.2.81: setAllowed(), for the modes without it
// v0.2.69: A click on the position asks for Go to...
// v0.1.66: Import and Export
// v0.1.54: The status bar can be hidden; a message still shows
// v0.1.46: A menu of its sections, and what a click on one does
// v0.1.43: Its numbers follow the Localization settings
// v0.0.41: Follows a change of language; the short form of the encoding
// v0.0.39: The sections never overlap; their short forms
// v0.0.16: The language's long name
// v0.0.15: Initial release

namespace chrono_text {

class Document;
class DocumentTabs;
class RecordingSign;
class StatusBarMenu;

// The six fields of the status bar for the current tab (description 02a section 12), left to right: the language,
// the length and lines, the position or selection, the line endings, the encoding, and INS or OVR.
class DocumentStatusBar : public QObject
{
    Q_OBJECT

public:
    // `settings` keep which sections show; without them all do at the start.
    DocumentStatusBar(QStatusBar *statusBar, DocumentTabs *tabs, QSettings *settings = nullptr);

    // The menu a click on a section opens: one of the menu bar's own. A section without one opens nothing.
    void setMenu(StatusBarSections::Section section, QMenu *menu) { m_menus[section] = menu; }

    // The boxes of its right click menu.
    StatusBarMenu *boxes() const { return m_boxes; }
    // Hidden, it comes back for as long as it has a message to tell. Kept only by keepShown().
    bool isShown() const { return m_isShown; }
    void setShown(bool isShown);
    // Off: only a message brings it up, whatever the setting says.
    void setAllowed(bool isAllowed);
    // Comes up for as long as a macro is recorded, and says so.
    void setRecording(bool isRecording);
    // The same for a macro that runs; that goes before "Recording".
    void setRunning(bool isRunning);
    void keepShown();
    void writeShown(QSettings &settings) const;
    static bool isKeptShown(const QSettings &settings);

    // How its numbers are written; shown at once. At the start, as the computer writes them.
    void setRegionalFormats(const CRegionalFormats &regionalFormats);

    // The fields' whole texts, left to right, whatever form is on screen.
    QStringList fieldTexts() const;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void goToAsked();
    // A click on "Recording".
    void stopAsked();

private:
    void follow(Document *document);
    void showSign();
    bool isWanted() const { return (m_isShown && m_isAllowed) || m_isRecording || m_isRunning; }
    QString number(qint64 value) const;
    void showAll();
    void showLanguage();
    void showSize();
    void showPosition();
    void showLineEnding();
    void showEncoding();
    void showTypingMode();
    void sectionClicked(StatusBarSections::Section section, const QPoint &globalPosition);

    DocumentTabs *m_tabs;
    QPointer<Document> m_document;
    QPointer<ScintillaEditBase> m_area;  // its text area that is followed
    StatusBarSections *m_sections;
    StatusBarMenu *m_boxes;
    RecordingSign *m_recording;
    QStatusBar *m_statusBar;
    QSettings *m_settings;
    bool m_isShown = true;
    bool m_isAllowed = true;
    bool m_isRecording = false;
    bool m_isRunning = false;
    std::array<QMenu *, StatusBarSections::sectionCount> m_menus{};
    CRegionalFormats m_regionalFormats;
};

} // namespace chrono_text
