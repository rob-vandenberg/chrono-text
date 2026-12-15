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


#include "documents/file_commands.h"

#include "documents/document.h"
#include "documents/document_file.h"
#include "documents/document_tabs.h"
#include "documents/encoding_detection.h"
#include "documents/languages.h"
#include "documents/encodings.h"

#include <ScintillaEditBase.h>

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QWidget>

#include <set>

// --- Version ------------------------------------------------------------
// file_commands.cpp 0.1.54

// --- Version history ----------------------------------------------------
// v0.1.54: Closing the last tab can leave the program
// v0.0.17: An opened file replaces a lone unchanged new tab
// v0.0.16: Files get their language on opening and on Save As
// v0.0.14: Files are read and written in their encoding
// v0.0.12: Files changed or deleted on disk, Reload from Disk; a file saved under a new name leaves the recent list
// v0.0.11: Initial release

namespace chrono_text {

namespace {

constexpr int manyFiles = 200;  // a folder with more files asks first

QString fullPath(const QString &path)
{
    return QDir::cleanPath(QFileInfo(path).absoluteFilePath());
}

} // namespace

FileCommands::FileCommands(DocumentTabs *tabs, QWidget *window, Asker asker, FileDialogs dialogs)
    : QObject(window)
    , m_tabs(tabs)
    , m_window(window)
    , m_asker(std::move(asker))
    , m_dialogs(std::move(dialogs))
{
    connect(m_tabs, &DocumentTabs::closeRequested, this, [this](Document *document) { close(document); });
}

void FileCommands::setAsker(Asker asker)
{
    m_asker = std::move(asker);
}

void FileCommands::setFileDialogs(FileDialogs dialogs)
{
    m_dialogs = std::move(dialogs);
}

Answer FileCommands::ask(const Question &question) const
{
    return m_asker(m_window, question);
}

Answer FileCommands::askQuestion(const Question &question) const
{
    return ask(question);
}

void FileCommands::showError(const QString &title, const QString &text) const
{
    Question error;
    error.kind = Question::Kind::Error;
    error.title = title;
    error.text = text;
    ask(error);
}

Document *FileCommands::documentWithPath(const QString &path) const
{
    for (Document *document : m_tabs->documents()) {
        if (!document->isNew() && document->path() == path)
            return document;
    }
    return nullptr;
}

Document *FileCommands::newFile()
{
    std::set<int> used;
    for (Document *document : m_tabs->documents()) {
        if (document->isNew())
            used.insert(document->newNumber());
    }
    int number = 1;
    while (used.count(number) != 0)
        ++number;
    Document *document = m_tabs->createDocument();
    document->setNewNumber(number);
    m_tabs->append(document);
    m_tabs->setCurrent(document);
    document->textArea()->setFocus();
    return document;
}

void FileCommands::open()
{
    QString folder;
    if (Document *current = m_tabs->current(); current != nullptr && !current->isNew())
        folder = QFileInfo(current->path()).absolutePath();
    openPaths(m_dialogs.chooseFilesToOpen(m_window, folder));
}

void FileCommands::openPaths(const QStringList &paths)
{
    for (const QString &path : paths) {
        if (QFileInfo(path).isDir())
            openFolder(path);
        else
            openPath(path);
    }
}

bool FileCommands::openFolder(const QString &folder)
{
    QStringList files;
    QDirIterator found(folder, QDir::Files | QDir::Hidden | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (found.hasNext())
        files.append(found.next());
    files.sort();
    if (files.size() > manyFiles) {
        Question question;
        question.title = tr("Amount of files to open is too large");
        question.text = tr("%1 files are about to be opened.\nAre you sure to open them?").arg(files.size());
        question.answers = {Answer::Yes, Answer::No};
        question.defaultAnswer = Answer::Yes;
        if (ask(question) != Answer::Yes)
            return false;
    }
    for (const QString &file : files)
        openPath(file);
    return true;
}

Document *FileCommands::openPath(const QString &path)
{
    const QString file = fullPath(path);
    if (Document *open = documentWithPath(file)) {
        m_tabs->setCurrent(open);
        open->textArea()->setFocus();
        return open;
    }
    const QFileInfo info(file);
    if (!info.exists()) {
        if (!info.absoluteDir().exists()) {
            showError(tr("Cannot open file"), tr("\"%1\" cannot be opened:\nFolder \"%2\" doesn't exist.")
                                                  .arg(file, info.absolutePath()));
            return nullptr;
        }
        Question create;
        create.title = tr("Create new file");
        create.text = tr("\"%1\" doesn't exist. Create it?").arg(file);
        create.answers = {Answer::Yes, Answer::No};
        create.defaultAnswer = Answer::Yes;
        if (ask(create) != Answer::Yes)
            return nullptr;
        QFile empty(file);
        if (!empty.open(QIODevice::WriteOnly)) {
            showError(tr("Create new file"), tr("Cannot create the file \"%1\".").arg(file));
            return nullptr;
        }
    }
    QByteArray bytes;
    if (!readWholeFile(file, bytes)) {
        showError(tr("ERROR"), tr("Cannot open file \"%1\".").arg(file));
        return nullptr;
    }
    // When the only tab is an unchanged new tab, the opened file takes its place (description 02a section 2.10).
    Document *replaced = m_tabs->count() == 1 && m_tabs->current()->isEmptyUnchangedNew() ? m_tabs->current() : nullptr;
    Document *document = m_tabs->createDocument();
    document->setPath(file);
    const DecodedFile decoded = decodeFile(bytes);
    document->setTextFromFile(decoded.text);
    document->setEncoding(decoded.encoding);
    document->setLanguage(languages::recognise(file, decoded.text));
    document->rememberDiskState();
    m_tabs->append(document);
    m_tabs->setCurrent(document);
    if (replaced != nullptr)
        m_tabs->remove(replaced);
    document->textArea()->setFocus();
    emit fileOpened(file);
    return document;
}

bool FileCommands::write(Document *document, const QString &path)
{
    switch (writeWholeFile(path, encodings::fromUtf8(document->bytes(), document->encoding()))) {
    case WriteResult::Written:
        return true;
    case WriteResult::DiskFull:
        showError(tr("Save failed"), tr("Failed to save file.\nIt seems there's not enough space on disk to save file. "
                                        "Your file is not saved."));
        return false;
    case WriteResult::Failed:
        showError(tr("Save failed"), tr("Please check whether if this file is opened in another program."));
        return false;
    }
    return false;
}

bool FileCommands::refusedAsReadOnly(const QString &path) const
{
    const QFileInfo file(path);
    if (!file.exists() || file.isWritable())
        return false;
    showError(tr("Save Failed - File is Read-Only"),
              tr("\"%1\"\nThe file is read-only and cannot be saved.\nPlease remove read-only then save your file.").arg(path));
    return true;
}

bool FileCommands::save(Document *document)
{
    if (document == nullptr)
        return false;
    if (document->isNew())
        return saveAs(document);
    if (!document->isUnsaved())
        return true;
    if (refusedAsReadOnly(document->path()) || !write(document, document->path()))
        return false;
    document->markSaved();
    document->rememberDiskState();
    return true;
}

bool FileCommands::saveAs(Document *document)
{
    if (document == nullptr)
        return false;
    const QString suggested = document->isNew() ? document->displayName() : document->path();
    const SaveChoice choice = m_dialogs.chooseSavePath(m_window, tr("Save As"), suggested, false);
    if (choice.path.isEmpty())
        return false;
    const QString file = fullPath(choice.path);
    if (Document *other = documentWithPath(file); other != nullptr && other != document) {
        showError(tr("ERROR"), tr("The file is already opened in Chrono Text."));
        m_tabs->setCurrent(other);
        return false;
    }
    // Writing beside the file and renaming would replace a read-only file, which the user does not expect.
    if (refusedAsReadOnly(file) || !write(document, file))
        return false;
    const QString oldPath = document->isNew() ? QString() : document->path();
    document->setPath(file);
    if (!document->isLanguageChosen())
        document->setLanguage(languages::recognise(file, document->bytes()));
    document->markSaved();
    document->rememberDiskState();
    if (!oldPath.isEmpty() && oldPath != file)
        emit fileClosed(oldPath);
    emit fileOpened(file);
    return true;
}

void FileCommands::saveCopyAs(Document *document)
{
    if (document == nullptr)
        return;
    const QString suggested = document->isNew() ? document->displayName() : document->path();
    const SaveChoice choice = m_dialogs.chooseSavePath(m_window, tr("Save a Copy As"), suggested, true);
    if (choice.path.isEmpty())
        return;
    const QString file = fullPath(choice.path);
    if (Document *open = documentWithPath(file)) {
        showError(tr("ERROR"), tr("The file is already opened in Chrono Text."));
        m_tabs->setCurrent(open);
        return;
    }
    if (!refusedAsReadOnly(file) && write(document, file) && choice.openCopy)
        openPath(file);
}

bool FileCommands::saveAll()
{
    bool allSaved = true;
    for (Document *document : m_tabs->documents()) {
        if (!document->isUnsaved())
            continue;
        if (document->isNew())
            m_tabs->setCurrent(document);  // the user sees which file the Save As dialog is for
        allSaved = save(document) && allSaved;
    }
    return allSaved;
}

void FileCommands::removeDocument(Document *document)
{
    const QString path = document->isNew() ? QString() : document->path();
    m_tabs->remove(document);
    if (!path.isEmpty())
        emit fileClosed(path);
}

bool FileCommands::keepOnlyTab()
{
    if (m_tabs->settings().closingTheLastLeaves)
        emit leaveAsked();
    return true;
}

bool FileCommands::closeDocuments(const std::vector<Document *> &documents, bool forExit)
{
    int unsaved = 0;
    for (Document *document : documents)
        unsaved += document->isUnsaved() ? 1 : 0;
    const bool several = unsaved > 1;
    // A question shows its tab; afterwards the tab the user was in becomes current again, when it is still open.
    Document *wasCurrent = m_tabs->current();
    bool yesToAll = false;
    bool noToAll = false;
    for (Document *document : documents) {
        if (document->isUnsaved()) {
            Answer answer = yesToAll ? Answer::Yes : noToAll ? Answer::No : Answer::Cancel;
            if (!yesToAll && !noToAll) {
                m_tabs->setCurrent(document);  // the user sees the file the question is about
                Question question;
                question.title = tr("Save");
                question.text = tr("Save file \"%1\" ?").arg(document->isNew() ? document->displayName() : document->path());
                question.answers = several ? std::vector<Answer>{Answer::Yes, Answer::No, Answer::Cancel, Answer::YesToAll, Answer::NoToAll}
                                           : std::vector<Answer>{Answer::Yes, Answer::No, Answer::Cancel};
                question.defaultAnswer = Answer::Yes;
                answer = ask(question);
            }
            if (answer == Answer::Cancel)
                return false;
            if (answer == Answer::YesToAll) {
                yesToAll = true;
                answer = Answer::Yes;
            } else if (answer == Answer::NoToAll) {
                noToAll = true;
                answer = Answer::No;
            }
            if (answer == Answer::Yes && !save(document))
                return false;
        }
        if (!forExit) {
            if (document == wasCurrent)
                wasCurrent = nullptr;
            removeDocument(document);
        }
    }
    if (!forExit && m_tabs->count() == 0) {
        newFile();
        keepOnlyTab();
    } else if (wasCurrent != nullptr) {
        m_tabs->setCurrent(wasCurrent);
    }
    if (Document *current = m_tabs->current())
        current->textArea()->setFocus();
    return true;
}

bool FileCommands::close(Document *document)
{
    if (document == nullptr)
        return false;
    // The only tab, unchanged, empty and new, stays: there is always one tab.
    if (m_tabs->count() == 1 && document->isEmptyUnchangedNew())
        return keepOnlyTab();
    return closeDocuments({document}, false);
}

bool FileCommands::closeAll()
{
    std::vector<Document *> all = m_tabs->documents();
    if (all.size() == 1 && all.front()->isEmptyUnchangedNew())
        return keepOnlyTab();
    return closeDocuments(all, false);
}

bool FileCommands::closeAllButActive()
{
    std::vector<Document *> others;
    for (Document *document : m_tabs->documents()) {
        if (document != m_tabs->current())
            others.push_back(document);
    }
    return closeDocuments(others, false);
}

bool FileCommands::closeAllButPinned()
{
    std::vector<Document *> unpinned;
    for (Document *document : m_tabs->documents()) {
        if (!document->isPinned())
            unpinned.push_back(document);
    }
    if (unpinned.size() == 1 && m_tabs->count() == 1 && unpinned.front()->isEmptyUnchangedNew())
        return keepOnlyTab();
    return closeDocuments(unpinned, false);
}

bool FileCommands::closeAllToLeft()
{
    std::vector<Document *> left;
    for (Document *document : m_tabs->documents()) {
        if (document == m_tabs->current())
            break;
        left.push_back(document);
    }
    return closeDocuments(left, false);
}

bool FileCommands::closeAllToRight()
{
    std::vector<Document *> right;
    bool pastCurrent = false;
    for (Document *document : m_tabs->documents()) {
        if (pastCurrent)
            right.push_back(document);
        if (document == m_tabs->current())
            pastCurrent = true;
    }
    return closeDocuments(right, false);
}

bool FileCommands::closeAllUnchanged()
{
    std::vector<Document *> unchanged;
    for (Document *document : m_tabs->documents()) {
        if (!document->isUnsaved())
            unchanged.push_back(document);
    }
    if (unchanged.size() == 1 && m_tabs->count() == 1 && unchanged.front()->isEmptyUnchangedNew())
        return keepOnlyTab();
    return closeDocuments(unchanged, false);
}

bool FileCommands::askToReload(Document *document) const
{
    Question question;
    question.title = tr("Reload");
    question.answers = {Answer::Yes, Answer::No};
    if (document->isUnsaved()) {
        question.text = tr("\"%1\"\n\nThis file has been modified by another program.\n"
                           "Do you want to reload it and lose the changes made in Chrono Text?").arg(document->path());
        question.defaultAnswer = Answer::No;
    } else {
        question.text = tr("\"%1\"\n\nThis file has been modified by another program.\nDo you want to reload it?")
                            .arg(document->path());
        question.defaultAnswer = Answer::Yes;
    }
    return ask(question) == Answer::Yes;
}

bool FileCommands::reload(Document *document)
{
    QByteArray bytes;
    if (!readWholeFile(document->path(), bytes)) {
        // This change is answered: the tab keeps its text, which now differs from the file, and is not asked again.
        document->rememberDiskState();
        document->markUnsaved();
        showError(tr("ERROR"), tr("Cannot open file \"%1\".").arg(document->path()));
        return false;
    }
    // The encoding the tab has stays, also one the user chose: the file is read again in it.
    const DecodedFile decoded = decodeFileAs(bytes, document->encoding());
    document->setTextFromFile(decoded.text);
    document->setEncoding(decoded.encoding);
    document->rememberDiskState();
    return true;
}

void FileCommands::checkCurrentOnDisk()
{
    Document *document = m_tabs->current();
    if (m_checkingDisk || document == nullptr)
        return;
    const Document::DiskState state = document->diskState();
    if (state == Document::DiskState::Same)
        return;
    m_checkingDisk = true;
    if (state == Document::DiskState::Missing) {
        Question keep;
        keep.title = tr("Keep non existing file");
        keep.text = tr("The file \"%1\" doesn't exist anymore.\nKeep this file in editor?").arg(document->path());
        keep.answers = {Answer::Yes, Answer::No};
        keep.defaultAnswer = Answer::Yes;
        if (ask(keep) == Answer::Yes) {
            document->rememberDiskState();
            document->markUnsaved();  // so it can be saved again
        } else {
            m_tabs->remove(document);
            if (m_tabs->count() == 0)
                newFile();
        }
    } else if (askToReload(document)) {
        reload(document);
    } else {
        document->rememberDiskState();
        document->markUnsaved();  // saving it writes this version over the other program's
    }
    m_checkingDisk = false;
}

void FileCommands::reloadFromDisk(Document *document)
{
    if (document == nullptr || document->isNew() || m_checkingDisk)
        return;
    if (!QFileInfo::exists(document->path())) {
        // Not asked about yet: the question "Keep non existing file"; kept already: there is nothing to read.
        if (document->diskState() == Document::DiskState::Missing)
            checkCurrentOnDisk();
        else
            showError(tr("ERROR"), tr("Cannot open file \"%1\".").arg(document->path()));
        return;
    }
    m_checkingDisk = true;
    if (!document->isUnsaved() || askToReload(document))
        reload(document);
    m_checkingDisk = false;
}

bool FileCommands::closeForExit()
{
    return closeDocuments(m_tabs->documents(), true);
}

} // namespace chrono_text
