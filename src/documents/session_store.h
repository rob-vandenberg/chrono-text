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

#include "documents/file_settings.h"

#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QTimer>

#include <map>
#include <set>

// --- Version ------------------------------------------------------------
// session_store.h 0.2.83

// --- Version history ----------------------------------------------------
// v0.2.83: The second area of tabs
// v0.1.55: What comes back at the start, and leaving after the questions
// v0.0.13: Initial release

class ScintillaEditBase;

namespace chrono_text {

class Document;
class DocumentTabs;

// Keeps the open tabs between starts, unsaved changes included (decision 12): every 7 seconds, when something
// changed, and at Exit, it writes the tabs' list to `folder` with a backup of each tab that has unsaved changes.
class SessionStore : public QObject
{
    Q_OBJECT

public:
    SessionStore(DocumentTabs *tabs, const QString &folder, QObject *parent = nullptr);

    // How long after a change the tabs are written.
    void setInterval(int seconds);
    // Shows the tabs kept at the last Exit or the last backup; false when none came back. Unsaved texts always come back,
    // whatever the settings: they are there only when nobody was asked about them.
    bool restore(const FileSettings &settings = {});
    // Writes the tabs now; false when they could not be written (a full disk, a folder that cannot be made).
    bool storeNow();
    // After the user answered for every unsaved text: the next start shows the saved files only. No more is written after it.
    bool storeAnswered();
    // Forgets the kept tabs and the copies of their texts, after Exit had to ask about them instead: the next start begins with one new tab.
    void forget();
    // Writes the tabs when something changed since the last time.
    void storeIfChanged();

private:
    void watch(Document *document);
    bool store(bool isAnswered);
    void show(const QJsonObject &list, const std::map<int, Document *> &opened);
    void keepSecondArea(QJsonObject &list, const std::map<const Document *, int> &places) const;
    // The document's text area in an area of tabs, or the only one it has.
    ScintillaEditBase *areaIn(const Document *document, int area) const;

    DocumentTabs *m_tabs;
    QString m_folder;
    QTimer m_timer;
    bool m_changed = false;
    std::map<Document *, QJsonObject> m_unreachable;  // what was kept of a tab whose file could not be read
    std::set<Document *> m_edited;  // documents whose text changed since their last backup
};

} // namespace chrono_text
