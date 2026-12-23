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
#include "documents/file_dialogs.h"
#include "documents/questions.h"

#include <QObject>
#include <QString>
#include <QStringList>

#include <utility>
#include <vector>

class QSettings;
class QWidget;

#include <functional>

// --- Version ------------------------------------------------------------
// file_commands.h 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v0.3.128: A tab that came from another instance, and one that went there
// v0.2.92: Backup, large files and dropped files
// v0.2.90: Sessions
// v0.2.89: Renamed and trashed files
// v0.2.84: Closes several chosen tabs
// v0.2.83: Two areas of tabs: a document with two tabs
// v0.2.76: Comments, inserting, clipboard, On Selection, Paste Special and Read-Only
// v0.1.57: File types per language; Append extension and its setting are one
// v0.1.55: The settings of Files
// v0.1.54: Closing the last tab can leave the program
// v0.0.14: Files are read and written in their encoding; askQuestion for the other commands
// v0.0.12: Files changed or deleted on disk, and Reload from Disk
// v0.0.11: Initial release

namespace chrono_text {

class Document;
class DocumentTabs;

// The File menu's commands on the open documents: New, Open, the saves and the closes, with their questions.
class FileCommands : public QObject
{
    Q_OBJECT

public:
    FileCommands(DocumentTabs *tabs, QWidget *window, Asker asker, FileDialogs dialogs);

    void setAsker(Asker asker);
    void setFileDialogs(FileDialogs dialogs);

    // Reads the settings of Files from here, and remembers the folder used last in it.
    void useSettings(QSettings *settings);
    const FileSettings &settings() const { return m_settings; }
    void setSettings(const FileSettings &settings);

    // The languages that have no file type in the dialogs.
    void setHiddenLanguages(const QStringList &hidden) { m_hiddenLanguages = hidden; }

    // A new, empty "new <n>" tab at the end, made current.
    Document *newFile();
    // Asks for files and opens them.
    void open();
    // Opens files and folders one after the other; the last one opened becomes current.
    void openPaths(const QStringList &paths);
    // Opens what was dropped on the window. What can't be opened is named in one message.
    void openDropped(const QStringList &paths);
    // Where a dropped folder goes when its files aren't opened.
    void setFolderTaker(std::function<void(const QString &folder)> taker) { m_takeFolder = std::move(taker); }
    // Before a file is read: whether it fits in the memory, and what the user says about one of 2 GB or more.
    enum class SizeAnswer { Open, TooLarge, No };
    SizeAnswer checkSize(const QString &file) const;

    // Opens one file, or makes its tab current when it is open already; null when it could not be opened.
    Document *openPath(const QString &path);
    // Reads a file into a document that has no tab yet; null when it can't be read. Without an encoding the file tells it.
    Document *read(const QString &file, const QString &encoding = {}) const;
    // That with this file; null when no tab has it.
    Document *openDocument(const QString &path) const { return documentWithPath(path); }
    // A file came in a tab in another way than by the commands here.
    void tellOpened(const QString &path) { emit fileOpened(path); }
    // Opens a file that the settings make a session, instead of showing its text: those of open(), the command line and of dropping.
    struct Sessions {
        std::function<bool(const QString &path)> isSession;
        std::function<void(const QString &path)> load;
    };
    void setSessions(Sessions sessions) { m_sessions = std::move(sessions); }
    // Where Open and Save start, when they start in the folder used last.
    void rememberFolder(const QString &path);
    // Where Open starts; empty: nothing says so.
    QString startFolder() const;

    // Each gives false when the document was not saved: cancelled, refused or failed.
    bool save(Document *document);
    bool saveAs(Document *document);
    void saveCopyAs(Document *document);
    bool saveAll();

    // Each gives false when a question was cancelled or a save did not happen; the tabs closed until then stay closed.
    bool close(Document *document);
    bool closeAll();
    bool closeAllButActive();
    bool closeAllButPinned();
    bool closeAllToLeft();
    bool closeAllToRight();
    bool closeAllUnchanged();
    // Chosen tabs with their area. A document that keeps a tab in the other area stays open there.
    bool closeTabs(const std::vector<std::pair<Document *, int>> &tabs);
    // The window got the focus: checks the files that are watched, as checkCurrentOnDisk() does the current one. A file that
    // could not be reached is read as soon as it can be, watched or not.
    void checkWatchedOnDisk();
    // Asks about the current file when another program changed or removed it since it was read or written here.
    void checkCurrentOnDisk();
    // Reads the file again; with unsaved changes it asks first.
    void reloadFromDisk(Document *document);

    // Shows a question with the program's asker, for the commands that work on documents.
    Answer askQuestion(const Question &question) const;

    // Whether a tab has this file.
    bool isOpen(const QString &path) const { return documentWithPath(path) != nullptr; }
    // The file of the document has another name now; its text and whether it is unsaved stay as they are.
    void takeRenamed(Document *document, const QString &path);
    // Its file is in the trash: the tab goes, without a question.
    void removeTrashed(Document *document);
    // A tab that came from another instance, not yet shown: in the place of its file's tab, which has no changes, or of the only tab when that
    // is new, empty and unchanged; else after the others. A new tab keeps its number, or takes the next free one.
    void showArrived(Document *document);
    // Its text went to another instance: the tab goes, without a question.
    void closeMoved(Document *document);

    // Before the program ends: asks about every unsaved document, closes nothing; false when cancelled.
    bool closeForExit();

signals:
    void fileOpened(const QString &path);
    // A file's tab closed, or its document was saved under another name.
    void fileClosed(const QString &path);
    // The user closed the last tab, and the settings say that this leaves the program.
    void leaveAsked();
    void settingsChanged();
    // Always Yes to the question of Save All: kept already.
    void saveAllNeverAsks();
    // "Append extension" was changed in a save dialog: kept already.
    void appendExtensionKept(bool appends);

private:
    Answer ask(const Question &question) const;
    // Changes one setting for good; changes in the Preferences window that are not applied yet stay so.
    void keepOne(const std::function<void(FileSettings &)> &change);
    // Asks where to save the document.
    SaveChoice choosePath(const Document *document, const QString &title, bool isCopy);
    void showError(const QString &title, const QString &text) const;
    Document *documentWithPath(const QString &path) const;
    bool openFolder(const QString &folder);
    // Whether the user wants so many files opened; not many are no question.
    bool mayOpenMany(qsizetype count) const;
    // As openPath(), of a file that is there. What fails is told, or added to `failed` when that is given.
    Document *openFile(const QString &file, QStringList *failed = nullptr);
    // Keeps the version on disk, where the settings say so. False: it can't be kept, and the user doesn't want to save then.
    bool keepOld(const QString &path) const;
    // Shows the read-only error when the file exists and may not be written.
    bool refusedAsReadOnly(const QString &path) const;
    bool write(Document *document, const QString &path);
    // The only tab, unchanged, empty and new, stays where it is.
    bool keepOnlyTab();
    bool closeDocuments(const std::vector<Document *> &documents, bool forExit);
    bool closeHere(const std::vector<Document *> &documents);
    void removeDocument(Document *document);
    // The question "Reload"; true when the user wants the file read again.
    bool askToReload(Document *document) const;
    bool reload(Document *document);
    bool readUnreachable(Document *document);
    // What the file on disk asks for now. `isAsked`: the user wants it, so also a file that is not watched.
    void check(Document *document, bool isAsked = false);
    QString suggestedPath(const Document *document) const;

    DocumentTabs *m_tabs;
    QWidget *m_window;
    Asker m_asker;
    FileDialogs m_dialogs;
    QSettings *m_settingsFile = nullptr;
    FileSettings m_settings;
    Sessions m_sessions;
    std::function<void(const QString &folder)> m_takeFolder;
    QStringList m_hiddenLanguages;
    bool m_checkingDisk = false;  // a question about the disk is open: it does not ask again
};

} // namespace chrono_text
