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

#include <QByteArray>
#include <QJsonObject>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QTimer>

#include <map>
#include <optional>
#include <set>

// --- Version ------------------------------------------------------------
// session_store.h 0.3.128

// --- Version history ----------------------------------------------------
// v0.3.128: A tab with unsaved changes goes to another instance through a copy
// v0.2.92: Large files
// v0.2.90: Restore Previous Session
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

    // The session of before this start: it stays what it is while the program runs, and leaving without any file doesn't replace it.
    // Whether something of it isn't here now.
    bool hasPrevious() const;
    struct Restored {
        int count = 0;        // of the tabs that came
        QStringList paths;    // the files that came
        QStringList missing;  // those that are gone or can't be read
    };
    // Adds what isn't here. A tab that is open stays as it is: an unsaved text kept for its file comes in a tab of its own.
    // `settings`: those in use, which a large file needs.
    Restored restorePrevious(const FileSettings &settings);
    // After the user answered for every unsaved text, and before forget(): the files that are open are the previous session of the next start.
    void keepAsPrevious();

    // Writes the tabs now; false when they could not be written (a full disk, a folder that cannot be made).
    bool storeNow();
    // After the user answered for every unsaved text: the next start shows the saved files only. No more is written after it.
    bool storeAnswered();
    // Forgets the kept tabs and the copies of their texts, after Exit had to ask about them instead: the next start begins with one new tab.
    void forget();
    // Writes the tabs when something changed since the last time.
    void storeIfChanged();

    // A tab that goes to another instance with its unsaved text, or new: a list of its own with a copy of its text, in "moving" in the folder
    // of the copies. `area`: that of its caret and scroll. The path of the list; empty when it can't be written.
    static QString handOver(const DocumentTabs *tabs, Document *document, int area, const QString &folder);
    struct HandedOver {
        QJsonObject tab;
        QByteArray text;
    };
    // Such a list with its text; none when it can't be read, or it isn't in "moving" of `folder`.
    static std::optional<HandedOver> readHandedOver(const QString &list, const QString &folder);
    // Its tab, not yet shown. `settings`: those in use, which a large text needs.
    static Document *takeOver(DocumentTabs *tabs, const HandedOver &handed, const FileSettings &settings);
    // Removes the list and its copy, once its tab is taken, or when it never goes.
    static void forgetHandedOver(const QString &list, const QString &folder);

private:
    void watch(Document *document);
    bool store(const QString &folder, bool isAnswered);
    // A tab of a list, with the text kept for it, or else its file. `isAtStart`: it has its own copy of the text, and a file that is gone shows empty.
    Document *make(const QJsonObject &tab, const std::optional<QByteArray> &keptText, const FileSettings &settings, bool isAtStart);
    // The same in `tabs`; `unreachable` keeps what was kept of a tab whose file could not be read.
    static Document *makeIn(DocumentTabs *tabs, std::map<Document *, QJsonObject> *unreachable, const QJsonObject &tab,
                            const std::optional<QByteArray> &keptText, const FileSettings &settings, bool isAtStart);
    static std::optional<QByteArray> keptText(const QString &folder, const QJsonObject &tab);
    // Copies the list of the last time and its texts, before this start changes them.
    void copyAsPrevious(const QByteArray &listBytes, const QJsonObject &list) const;
    bool isHere(int index, const QJsonObject &tab) const;
    Document *documentOf(const QString &path) const;
    void show(const QJsonObject &list, const std::map<int, Document *> &opened);
    void keepSecondArea(QJsonObject &list, const std::map<const Document *, int> &places) const;
    // The document's text area in an area of tabs, or the only one it has.
    ScintillaEditBase *areaIn(const Document *document, int area) const;

    DocumentTabs *m_tabs;
    QString m_folder;
    QTimer m_timer;
    QString m_previousFolder;
    QJsonObject m_previous;                       // the list of before this start
    std::map<int, QPointer<Document>> m_came;     // the tabs that came of it, by their place in the list
    bool m_changed = false;
    std::map<Document *, QJsonObject> m_unreachable;  // what was kept of a tab whose file could not be read
    std::set<Document *> m_edited;  // documents whose text changed since their last backup
};

} // namespace chrono_text
