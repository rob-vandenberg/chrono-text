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
#include <QString>
#include <QTimer>

#include <set>

// --- Version ------------------------------------------------------------
// session_store.h 0.0.13

// --- Version history ----------------------------------------------------
// v0.0.13: Initial release

namespace chrono_text {

class Document;
class DocumentTabs;

// Keeps the open tabs between starts, unsaved changes included (decision 12): every 7 seconds, when something
// changed, and at Exit, it writes the tabs' list to `folder` with a backup of each tab that has unsaved changes.
class SessionStore : public QObject
{
    Q_OBJECT

public:
    static constexpr int intervalMilliseconds = 7000;

    SessionStore(DocumentTabs *tabs, const QString &folder, QObject *parent = nullptr);

    // Shows the tabs kept at the last Exit or the last backup; false when there were none.
    bool restore();
    // Writes the tabs now; false when they could not be written (a full disk, a folder that cannot be made).
    bool storeNow();
    // Forgets the kept tabs, after Exit had to ask about them instead: the next start begins with one new tab.
    void forget();
    // Writes the tabs when something changed since the last time.
    void storeIfChanged();

private:
    void watch(Document *document);

    DocumentTabs *m_tabs;
    QString m_folder;
    QTimer m_timer;
    bool m_changed = false;
    std::set<Document *> m_edited;  // documents whose text changed since their last backup
};

} // namespace chrono_text
