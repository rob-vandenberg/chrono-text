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

#include "chrono/dialog/file_name.h"
#include "documents/document.h"
#include "documents/document_file.h"
#include "documents/document_tabs.h"
#include "documents/encoding_detection.h"
#include "documents/languages.h"
#include "documents/encodings.h"
#include "documents/large_files.h"
#include "documents/old_version.h"
#include "documents/text_place.h"
#include "files_on_disk/shown_path.h"

#include <ScintillaEditBase.h>

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QPointer>
#include <QSettings>
#include <QWidget>

#include <algorithm>
#include <set>

// --- Version ------------------------------------------------------------
// file_commands.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Closing several tabs skips one that is gone by then: the old text of a comparison
// v1.2.174: Paths are shown as Windows writes them
// v1.2.156: The order of the buttons of Save with several files is written out
// v0.3.128: A tab that came from another instance, and one that went there
// v0.2.92: Backup, large files and dropped files
// v0.2.90: Sessions
// v0.2.89: Renamed and trashed files
// v0.2.84: Closes several chosen tabs
// v0.2.83: Two areas of tabs: a document with two tabs
// v0.2.81: A tab that follows its file is not read again or asked about
// v0.1.57: File types per language; Append extension and its setting are one
// v0.1.56: A reload keeps the lines in view and the caret
// v0.1.55: The settings of Files
// v0.1.54: Closing the last tab can leave the program
// v0.0.17: An opened file replaces a lone unchanged new tab
// v0.0.16: Files get their language on opening and on Save As
// v0.0.14: Files are read and written in their encoding
// v0.0.12: Files changed or deleted on disk, Reload from Disk; a file saved under a new name leaves the recent list
// v0.0.11: Initial release

namespace chrono_text {

namespace {

const QString lastFolderKey = QStringLiteral("files/last-used");
constexpr int manyFiles = 200;  // a folder with more files asks first

QString fullPath(const QString &path)
{
    return QDir::cleanPath(QFileInfo(path).absoluteFilePath());
}

// Every file in a folder and the folders in it.
QStringList filesIn(const QString &folder)
{
    QStringList files;
    QDirIterator found(folder, QDir::Files | QDir::Hidden | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (found.hasNext())
        files.append(found.next());
    files.sort();
    return files;
}

// As "2.4 GB".
QString sizeInWords(qint64 bytes)
{
    return QLocale().formattedDataSize(bytes, 1, QLocale::DataSizeTraditionalFormat);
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

void FileCommands::useSettings(QSettings *settings)
{
    m_settingsFile = settings;
    m_settings = keptFileSettings(settings);
}

void FileCommands::setSettings(const FileSettings &settings)
{
    if (settings == m_settings)
        return;
    m_settings = settings;
    emit settingsChanged();
}

QString FileCommands::startFolder() const
{
    QString folder;
    switch (m_settings.startFolder) {
    case FileSettings::StartFolder::OfCurrentFile:
        if (const Document *current = m_tabs->current(); current != nullptr && !current->isNew())
            folder = QFileInfo(current->path()).absolutePath();
        return folder;
    case FileSettings::StartFolder::LastUsed:
        if (m_settingsFile != nullptr)
            folder = m_settingsFile->value(lastFolderKey).toString();
        break;
    case FileSettings::StartFolder::This:
        folder = m_settings.folder;
        break;
    }
    return !folder.isEmpty() && QFileInfo(folder).isDir() ? folder : QString();
}

void FileCommands::rememberFolder(const QString &path)
{
    if (m_settingsFile != nullptr)
        m_settingsFile->setValue(lastFolderKey, QFileInfo(path).absolutePath());
}

QString FileCommands::suggestedPath(const Document *document) const
{
    const QString name = document->isNew() ? document->suggestedFileName() : QFileInfo(document->path()).fileName();
    const QString folder = m_settings.startFolder == FileSettings::StartFolder::OfCurrentFile ? QString() : startFolder();
    if (!folder.isEmpty())
        return QDir(folder).filePath(name);
    return document->isNew() ? name : document->path();
}

void FileCommands::keepOne(const std::function<void(FileSettings &)> &change)
{
    if (m_settingsFile != nullptr) {
        FileSettings kept = keptFileSettings(m_settingsFile);
        change(kept);
        keepFileSettings(*m_settingsFile, kept);
    }
    FileSettings settings = m_settings;
    change(settings);
    setSettings(settings);
}

SaveChoice FileCommands::choosePath(const Document *document, const QString &title, bool isCopy)
{
    SaveTypes types{.all = fileTypes(m_hiddenLanguages), .appendsExtension = m_settings.appendsExtension};
    types.ofLanguage = fileTypeOf(types.all, document->language());
    // A file such as Makefile or LICENSE has no extension on purpose, and gets none by itself.
    types.startsWithAll = !document->isNew() && !QFileInfo(document->path()).fileName().contains(QLatin1Char('.'));
    const SaveChoice choice = m_dialogs.chooseSavePath(m_window, title, suggestedPath(document), isCopy, types);
    if (choice.appendsExtension.has_value() && *choice.appendsExtension != m_settings.appendsExtension) {
        keepOne([&choice](FileSettings &settings) { settings.appendsExtension = *choice.appendsExtension; });
        emit appendExtensionKept(m_settings.appendsExtension);
    }
    return choice;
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
    document->setEncoding(m_settings.encoding);
    document->setLanguage(m_settings.language);
    document->setLineEnding(m_settings.lineEnding == FileSettings::LineEnding::Windows ? SC_EOL_CRLF
                            : m_settings.lineEnding == FileSettings::LineEnding::Macintosh ? SC_EOL_CR : SC_EOL_LF);
    document->setNamedByFirstLine(m_settings.firstLineNamesTab);
    m_tabs->append(document);
    m_tabs->setCurrent(document);
    document->textArea()->setFocus();
    return document;
}

void FileCommands::open()
{
    const QStringList chosen = m_dialogs.chooseFilesToOpen(m_window, startFolder(), fileTypes(m_hiddenLanguages));
    if (!chosen.isEmpty())
        rememberFolder(chosen.constFirst());
    openPaths(chosen);
}

void FileCommands::openPaths(const QStringList &paths)
{
    for (const QString &path : paths) {
        if (QFileInfo(path).isDir())
            openFolder(path);
        else if (m_sessions.isSession && m_sessions.isSession(path))
            m_sessions.load(fullPath(path));
        else
            openPath(path);
    }
}

void FileCommands::openDropped(const QStringList &paths)
{
    QStringList files;
    QStringList folders;
    QStringList failed;
    for (const QString &path : paths) {
        const QFileInfo info(path);
        if (!info.isReadable() || (!info.isDir() && !info.isFile()))
            failed << shownPath(path);
        else
            (info.isDir() ? folders : files) << fullPath(path);
    }
    QStringList inFolders;
    for (const QString &folder : folders) {
        if (m_settings.opensDroppedFolders)
            inFolders += filesIn(folder);
        else if (m_takeFolder)
            m_takeFolder(folder);
    }
    if (!inFolders.isEmpty() && mayOpenMany(inFolders.size() + files.size())) {
        for (const QString &file : inFolders)
            openFile(file, &failed);
    }
    for (const QString &file : files) {
        if (m_sessions.isSession && m_sessions.isSession(file))
            m_sessions.load(file);
        else
            openFile(file, &failed);
    }
    if (m_tabs->current() != nullptr)
        m_tabs->current()->textArea()->setFocus();
    if (failed.isEmpty())
        return;
    constexpr qsizetype mostShown = 15;
    Question question;
    question.kind = Question::Kind::Error;
    question.title = tr("ERROR");
    question.text = tr("These can't be opened:") + QLatin1Char('\n') + failed.mid(0, mostShown).join(QLatin1Char('\n'));
    if (failed.size() > mostShown)
        question.text += QLatin1Char('\n') + tr("and %1 more").arg(failed.size() - mostShown);
    ask(question);
}

bool FileCommands::mayOpenMany(qsizetype count) const
{
    if (count <= manyFiles)
        return true;
    Question question;
    question.title = tr("Amount of files to open is too large");
    question.text = tr("%1 files are about to be opened.\nAre you sure to open them?").arg(count);
    question.answers = {Answer::Yes, Answer::No};
    question.defaultAnswer = Answer::Yes;
    return ask(question) == Answer::Yes;
}

bool FileCommands::openFolder(const QString &folder)
{
    const QStringList files = filesIn(folder);
    if (!mayOpenMany(files.size()))
        return false;
    for (const QString &file : files)
        openPath(file);
    return true;
}
Document *FileCommands::read(const QString &file, const QString &encoding) const
{
    QByteArray bytes;
    if (QFileInfo(file).isDir() || !readWholeFile(file, bytes))
        return nullptr;
    const DecodedFile decoded = encoding.isEmpty() ? decodeFile(bytes, {m_settings.detectsCharacterSet, m_settings.opensAsciiAsUtf8}) : decodeFileAs(bytes, encoding);
    const qint64 size = std::max(bytes.size(), decoded.text.size());
    bytes.clear();
    Document *document = m_tabs->createDocument(size >= large_files::forLargeText);
    document->setPath(file);
    large_files::limit(document, size, m_settings);
    document->setTextFromFile(decoded.text);
    document->setEncoding(decoded.encoding);
    document->setLanguage(languages::recognise(file, decoded.text));
    document->rememberDiskState();
    return document;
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
                                                  .arg(shownPath(file), shownPath(info.absolutePath())));
            return nullptr;
        }
        if (!chrono::canBeFileName(info.fileName())) {
            showError(tr("Cannot open file"), tr("\"%1\" cannot be opened:\nA file can't have this name.").arg(shownPath(file)));
            return nullptr;
        }
        Question create;
        create.title = tr("Create new file");
        create.text = tr("\"%1\" doesn't exist. Create it?").arg(shownPath(file));
        create.answers = {Answer::Yes, Answer::No};
        create.defaultAnswer = Answer::Yes;
        if (ask(create) != Answer::Yes)
            return nullptr;
        QFile empty(file);
        if (!empty.open(QIODevice::WriteOnly)) {
            showError(tr("Create new file"), tr("Cannot create the file \"%1\".").arg(shownPath(file)));
            return nullptr;
        }
    }
    return openFile(file);
}

FileCommands::SizeAnswer FileCommands::checkSize(const QString &file) const
{
    const qint64 size = QFileInfo(file).size();
    if (!large_files::fitsInMemory(size))
        return SizeAnswer::TooLarge;
    if (size < large_files::huge || m_settings.opensHugeWithoutAsking)
        return SizeAnswer::Open;
    Question question;
    question.kind = Question::Kind::Warning;
    question.title = tr("Open");
    question.text = QStringLiteral("\"%1\"\n\n").arg(shownPath(file)) + tr("Opening a file of %1 can take long and needs as much memory. Open it?").arg(sizeInWords(size));
    question.answers = {Answer::Yes, Answer::No};
    question.defaultAnswer = Answer::No;
    return ask(question) == Answer::Yes ? SizeAnswer::Open : SizeAnswer::No;
}

Document *FileCommands::openFile(const QString &file, QStringList *failed)
{
    if (Document *open = documentWithPath(file)) {
        m_tabs->setCurrent(open);
        open->textArea()->setFocus();
        return open;
    }
    const SizeAnswer size = checkSize(file);
    if (size == SizeAnswer::No)
        return nullptr;
    if (size == SizeAnswer::TooLarge) {
        const qint64 bytes = QFileInfo(file).size();
        if (failed != nullptr)
            failed->append(tr("%1 (too large for the memory of this computer)").arg(shownPath(file)));
        else
            showError(tr("ERROR"), tr("\"%1\" is too large for the memory of this computer.\nThe file is %2, and opening it needs %3 of free memory.")
                                       .arg(shownPath(file), sizeInWords(bytes), sizeInWords(large_files::memoryNeeded(bytes))));
        return nullptr;
    }
    // When the only tab is an unchanged new tab, the opened file takes its place (description 02a section 2.10).
    Document *replaced = m_tabs->count() == 1 && m_tabs->current()->isEmptyUnchangedNew() ? m_tabs->current() : nullptr;
    Document *document = read(file);
    if (document == nullptr) {
        if (failed != nullptr)
            failed->append(shownPath(file));
        else
            showError(tr("ERROR"), tr("Cannot open file \"%1\".").arg(shownPath(file)));
        return nullptr;
    }
    m_tabs->append(document);
    m_tabs->setCurrent(document);
    if (replaced != nullptr)
        m_tabs->remove(replaced);
    document->textArea()->setFocus();
    emit fileOpened(file);
    return document;
}

bool FileCommands::keepOld(const QString &path) const
{
    const QString folder = keepOldVersion(path, oldVersionRules(m_settings), QDateTime::currentDateTime());
    if (folder.isEmpty())
        return true;
    Question question;
    question.kind = Question::Kind::Warning;
    question.title = tr("Backup");
    question.text = tr("The old version of the file could not be kept in \"%1\". Save anyway?").arg(shownPath(folder));
    question.answers = {Answer::Yes, Answer::No};
    question.defaultAnswer = Answer::No;
    return ask(question) == Answer::Yes;
}

bool FileCommands::write(Document *document, const QString &path)
{
    if (!keepOld(path))
        return false;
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
              tr("\"%1\"\nThe file is read-only and cannot be saved.\nPlease remove read-only then save your file.").arg(shownPath(path)));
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
    const SaveChoice choice = choosePath(document, tr("Save As"), false);
    if (choice.path.isEmpty())
        return false;
    rememberFolder(choice.path);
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
    document->setUnreachable(false);
    document->setPath(file);
    if (!document->isLanguageChosen()) {
        // A new file whose name says nothing keeps the language new files have.
        const QString recognised = languages::recognise(file, document->bytes());
        if (!oldPath.isEmpty() || recognised != languages::normal)
            document->setLanguage(recognised);
    }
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
    const SaveChoice choice = choosePath(document, tr("Save a Copy As"), true);
    if (choice.path.isEmpty())
        return;
    rememberFolder(choice.path);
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
    std::vector<Document *> unsaved;
    for (Document *document : m_tabs->documents()) {
        if (document->isUnsaved())
            unsaved.push_back(document);
    }
    const bool isOnlyCurrent = unsaved.size() == 1 && unsaved.front() == m_tabs->current();
    if (m_settings.asksBeforeSaveAll && !unsaved.empty() && !isOnlyCurrent) {
        Question question;
        question.title = tr("Save All");
        question.text = tr("Are you sure you want to save all modified files?");
        question.answers = {Answer::Yes, Answer::AlwaysYes, Answer::No};
        question.defaultAnswer = Answer::Yes;
        const Answer answer = ask(question);
        if (answer == Answer::No)
            return false;
        if (answer == Answer::AlwaysYes) {
            keepOne([](FileSettings &settings) { settings.asksBeforeSaveAll = false; });
            emit saveAllNeverAsks();
        }
    }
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

void FileCommands::takeRenamed(Document *document, const QString &path)
{
    document->setPath(path);
    if (!document->isLanguageChosen())
        document->setLanguage(languages::recognise(path, document->bytes()));
    emit fileOpened(path);  // it is no closed file, if it was one under this name
}

void FileCommands::removeTrashed(Document *document)
{
    m_tabs->remove(document);
    if (m_tabs->count() == 0) {
        newFile();
        keepOnlyTab();
    }
    m_tabs->current()->textArea()->setFocus();
}

void FileCommands::showArrived(Document *document)
{
    Document *replaced = document->isNew() ? nullptr : documentWithPath(document->path());
    if (replaced == nullptr && m_tabs->count() == 1 && m_tabs->current()->isEmptyUnchangedNew())
        replaced = m_tabs->current();
    if (document->isNew()) {
        std::set<int> used;
        for (const Document *each : m_tabs->documents()) {
            if (each != replaced && each->isNew())
                used.insert(each->newNumber());
        }
        int number = document->newNumber();
        while (used.count(number) != 0)
            ++number;
        document->setNewNumber(number);
    }
    int index = -1;
    for (int area = 0; replaced != nullptr && area < 2 && index < 0; ++area) {
        const std::vector<Document *> here = m_tabs->documentsIn(area);
        if (const auto found = std::find(here.begin(), here.end(), replaced); found != here.end()) {
            m_tabs->useArea(area);
            index = static_cast<int>(found - here.begin());
        }
    }
    m_tabs->append(document);
    if (index >= 0)
        m_tabs->move(document, index);
    m_tabs->setCurrent(document);
    if (replaced != nullptr)
        m_tabs->remove(replaced);
    document->textArea()->setFocus();
    if (!document->isNew())
        emit fileOpened(document->path());
}

void FileCommands::closeMoved(Document *document)
{
    removeDocument(document);
    if (m_tabs->count() == 0) {
        newFile();
        keepOnlyTab();
    }
    m_tabs->current()->textArea()->setFocus();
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
    QPointer<Document> wasCurrent = m_tabs->current();
    const int wasArea = m_tabs->areaInUse();
    // While a question is open the old text of a comparison can close, because the file it belongs to is gone.
    const std::vector<QPointer<Document>> known(documents.begin(), documents.end());
    bool yesToAll = false;
    bool noToAll = false;
    for (const QPointer<Document> &document : known) {
        if (document == nullptr)
            continue;
        if (document->isUnsaved()) {
            Answer answer = yesToAll ? Answer::Yes : noToAll ? Answer::No : Answer::Cancel;
            if (!yesToAll && !noToAll) {
                m_tabs->setCurrent(document);  // the user sees the file the question is about
                Question question;
                question.title = tr("Save");
                question.text = tr("Save file \"%1\" ?").arg(document->isNew() ? document->displayName() : shownPath(document->path()));
                question.answers = several ? std::vector<Answer>{Answer::Yes, Answer::YesToAll, Answer::No, Answer::NoToAll, Answer::Cancel}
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
        m_tabs->setCurrent(wasCurrent, wasArea);
    }
    if (Document *current = m_tabs->current())
        current->textArea()->setFocus();
    return true;
}

bool FileCommands::close(Document *document)
{
    if (document == nullptr)
        return false;
    if (m_tabs->isCloned(document)) {
        m_tabs->closeClone(document);  // the text stays in the other area: nothing to ask
        m_tabs->current()->textArea()->setFocus();
        return true;
    }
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
    if (!closeDocuments(others, false))
        return false;
    m_tabs->closeClone(m_tabs->current(), 1 - m_tabs->areaInUse());
    return true;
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

// Only the tabs of the area in use: a document that has one in the other area too stays open there.
bool FileCommands::closeHere(const std::vector<Document *> &documents)
{
    std::vector<Document *> clones;
    std::vector<Document *> others;
    for (Document *document : documents)
        (m_tabs->isCloned(document) ? clones : others).push_back(document);
    if (!closeDocuments(others, false))
        return false;
    for (Document *document : clones)
        m_tabs->closeClone(document);
    return true;
}

bool FileCommands::closeTabs(const std::vector<std::pair<Document *, int>> &tabs)
{
    std::vector<std::pair<Document *, int>> clones;
    std::vector<Document *> whole;
    for (const auto &[document, area] : tabs) {
        const auto chosen = std::count_if(tabs.begin(), tabs.end(), [&document = document](const auto &each) { return each.first == document; });
        if (m_tabs->isCloned(document) && chosen == 1)
            clones.emplace_back(document, area);
        else if (std::find(whole.begin(), whole.end(), document) == whole.end())
            whole.push_back(document);
    }
    if (whole.size() == 1 && m_tabs->count() == 1 && whole.front()->isEmptyUnchangedNew())
        return keepOnlyTab();
    if (!whole.empty() && !closeDocuments(whole, false))
        return false;
    for (const auto &[document, area] : clones)
        m_tabs->closeClone(document, area);
    m_tabs->current()->textArea()->setFocus();
    return true;
}

bool FileCommands::closeAllToLeft()
{
    std::vector<Document *> left;
    for (Document *document : m_tabs->documentsHere()) {
        if (document == m_tabs->current())
            break;
        left.push_back(document);
    }
    return closeHere(left);
}

bool FileCommands::closeAllToRight()
{
    std::vector<Document *> right;
    bool pastCurrent = false;
    for (Document *document : m_tabs->documentsHere()) {
        if (pastCurrent)
            right.push_back(document);
        if (document == m_tabs->current())
            pastCurrent = true;
    }
    return closeHere(right);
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
                           "Do you want to reload it and lose the changes made in Chrono Text?").arg(shownPath(document->path()));
        question.defaultAnswer = Answer::No;
    } else {
        question.text = tr("\"%1\"\n\nThis file has been modified by another program.\nDo you want to reload it?")
                            .arg(shownPath(document->path()));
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
        showError(tr("ERROR"), tr("Cannot open file \"%1\".").arg(shownPath(document->path())));
        return false;
    }
    // The encoding the tab has stays, also one the user chose: the file is read again in it.
    const DecodedFile decoded = decodeFileAs(bytes, document->encoding());
    if (decoded.text.size() >= large_files::huge && !document->isForLargeText()) {
        document->rememberDiskState();
        document->markUnsaved();
        showError(tr("ERROR"), tr("\"%1\" is larger than 2 GB now. Close its tab and open the file again to read it.").arg(shownPath(document->path())));
        return false;
    }
    std::vector<std::pair<ScintillaEditBase *, ReloadPlace>> places;
    for (ScintillaEditBase *textArea : document->textAreas())
        places.emplace_back(textArea, ReloadPlace(textArea));
    document->setTextFromFile(decoded.text);
    for (const auto &[textArea, place] : places)
        place.putBack(textArea);
    document->setEncoding(decoded.encoding);
    document->rememberDiskState();
    return true;
}

bool FileCommands::readUnreachable(Document *document)
{
    QByteArray bytes;
    const qint64 size = QFileInfo(document->path()).size();
    if (size >= large_files::forLargeText || !large_files::fitsInMemory(size) || !readWholeFile(document->path(), bytes))
        return false;
    document->setUnreachable(false);
    const DecodedFile decoded = decodeFileAs(bytes, document->encoding());
    large_files::limit(document, size, m_settings);
    document->setTextFromFile(decoded.text);
    document->setEncoding(decoded.encoding);
    document->rememberDiskState();
    emit document->reached();
    return true;
}

void FileCommands::checkCurrentOnDisk()
{
    if (m_checkingDisk || m_tabs->current() == nullptr)
        return;
    m_checkingDisk = true;
    check(m_tabs->current());
    m_checkingDisk = false;
}

void FileCommands::checkWatchedOnDisk()
{
    if (m_checkingDisk)
        return;
    m_checkingDisk = true;
    const auto isOpen = [this](const Document *document) {
        const std::vector<Document *> open = m_tabs->documents();
        return std::find(open.begin(), open.end(), document) != open.end();
    };
    Document *wasCurrent = m_tabs->current();
    const int wasArea = m_tabs->areaInUse();
    for (Document *document : m_tabs->documents()) {
        if (isOpen(document) && (document == wasCurrent || document->isUnreachable() || m_settings.watch == FileSettings::Watch::AllFiles))
            check(document);
    }
    if (m_tabs->current() != wasCurrent && isOpen(wasCurrent))
        m_tabs->setCurrent(wasCurrent, wasArea);
    m_checkingDisk = false;
}

void FileCommands::check(Document *document, bool isAsked)
{
    if (document->isUnreachable()) {
        readUnreachable(document);
        return;
    }
    if (document->isFollowing())
        return;  // it is read all the time
    if (m_settings.watch == FileSettings::Watch::None && !isAsked)
        return;
    const Document::DiskState state = document->diskState();
    if (state == Document::DiskState::Same)
        return;
    const bool asks = state == Document::DiskState::Missing || !m_settings.reloadsWithoutAsking || document->isUnsaved();
    if (asks)
        m_tabs->setCurrent(document);  // the user sees the file the question is about
    if (state == Document::DiskState::Missing) {
        Question keep;
        keep.title = tr("Keep non existing file");
        keep.text = tr("The file \"%1\" doesn't exist anymore.\nKeep this file in editor?").arg(shownPath(document->path()));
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
    } else if (!asks || askToReload(document)) {
        if (reload(document) && m_settings.goesToLastLine) {
            const ScintillaEditBase *area = document->textArea();
            area->send(SCI_GOTOLINE, static_cast<Scintilla::uptr_t>(area->send(SCI_GETLINECOUNT) - 1));
        }
    } else {
        document->rememberDiskState();
        document->markUnsaved();  // saving it writes this version over the other program's
    }
}

void FileCommands::reloadFromDisk(Document *document)
{
    if (document == nullptr || document->isNew() || document->isFollowing() || m_checkingDisk)
        return;
    if (document->isUnreachable() && readUnreachable(document))
        return;
    if (!QFileInfo::exists(document->path())) {
        // Not asked about yet: the question "Keep non existing file"; kept already: there is nothing to read.
        if (document->diskState() == Document::DiskState::Missing) {
            m_checkingDisk = true;
            check(document, true);
            m_checkingDisk = false;
        } else {
            showError(tr("ERROR"), tr("Cannot open file \"%1\".").arg(shownPath(document->path())));
        }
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
