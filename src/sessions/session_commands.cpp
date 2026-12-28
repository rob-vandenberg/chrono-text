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

#include "sessions/session_commands.h"

#include "documents/document.h"
#include "documents/document_file.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "documents/languages.h"
#include "user_languages/language_key.h"
#include "documents/questions.h"
#include "documents/session_store.h"
#include "files_on_disk/shown_path.h"
#include "workspace/folder_tree.h"
#include "workspace/workspace_panel.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>

#include <algorithm>
#include <array>
#include <set>

// --- Version ------------------------------------------------------------
// session_commands.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v2.0.197: Sessions with the languages of the user
// v1.2.174: Paths are shown as Windows writes them
// v1.2.172: On Windows a path of Windows is one of its own
// v0.3.126: The session of now, and writing it when the window closes; the extension through session_file
// v0.2.92: Large files
// v0.2.90: Initial release

namespace chrono_text {

namespace {

// A path of the other system, such as "C:\\one.txt", is nowhere here.
bool isOfWindows(const QString &path)
{
#ifdef Q_OS_WIN
    Q_UNUSED(path)
    return false;
#else
    static const QRegularExpression drive(QStringLiteral("^([A-Za-z]:[\\\\/]|\\\\\\\\)"));
    return drive.match(path).hasMatch();
#endif
}

// The names, one on a line; not more than fit on a screen.
QString listed(const QStringList &names)
{
    constexpr qsizetype most = 15;
    QString text = names.mid(0, most).join(QLatin1Char('\n'));
    if (names.size() > most)
        text += QLatin1Char('\n') + SessionCommands::tr("and %1 more").arg(names.size() - most);
    return text;
}

// The language of the program that has this text in the menu; empty when there is none.
QString languageWith(const QString &menuText)
{
    const std::vector<LanguageInfo> &all = languages::all();
    const auto found = std::find_if(all.begin(), all.end(), [&menuText](const LanguageInfo &each) { return menuText == QLatin1String(each.menuText); });
    return found == all.end() ? QString() : found->name;
}

QString menuTextOf(const QString &language)
{
    if (language == user_language_key::scratch)
        return QStringLiteral("User-Defined");
    if (user_language_key::isOne(language)) {
        // One with the name of a language of the program keeps its key.
        const QString name = user_language_key::nameIn(language);
        return languageWith(name).isEmpty() ? name : language;
    }
    const LanguageInfo *info = languages::find(language);
    return QLatin1String((info == nullptr ? languages::all().front() : *info).menuText);
}

} // namespace

SessionCommands::SessionCommands(const Parts &parts, const std::map<Command, QAction *> &actions)
    : QObject(parts.window)
    , m_parts(parts)
    , m_actions(actions)
    , m_dialogs(standardSessionDialogs())
{
    connect(m_parts.tabs, &DocumentTabs::arrangementChanged, this, &SessionCommands::showUsable);
    connect(m_parts.tabs, &DocumentTabs::documentChanged, this, &SessionCommands::showUsable);
    showUsable();
}

void SessionCommands::showUsable()
{
    const std::vector<Document *> all = m_parts.tabs->documents();
    m_actions.at(Command::SaveSession)->setEnabled(std::any_of(all.begin(), all.end(), [](const Document *each) { return !each->isNew(); }));
    m_actions.at(Command::RestorePreviousSession)->setEnabled(m_parts.store != nullptr && m_parts.store->hasPrevious());
}

bool SessionCommands::run(Command command)
{
    switch (command) {
    case Command::LoadSession:
        choose();
        return true;
    case Command::SaveSession:
        save();
        return true;
    case Command::RestorePreviousSession:
        restorePrevious();
        return true;
    default:
        return false;
    }
}

QString SessionCommands::extension() const
{
    return sessionExtensionOf(m_parts.files->settings().sessionExtension);
}

bool SessionCommands::isSession(const QString &path) const
{
    return isSessionPath(path, m_parts.files->settings().sessionExtension);
}

void SessionCommands::tell(const QString &title, const QString &text, bool isError) const
{
    Question question;
    question.kind = isError ? Question::Kind::Error : Question::Kind::Information;
    question.title = title;
    question.text = text;
    m_parts.files->askQuestion(question);
}

void SessionCommands::tellMissing(const QString &title, const QStringList &missing) const
{
    if (!missing.isEmpty())
        tell(title, tr("These files can't be opened, or aren't there any more:") + QLatin1Char('\n') + shownPath(listed(missing)), false);
}

void SessionCommands::choose()
{
    const QString path = m_dialogs.chooseToLoad(m_parts.window, m_parts.files->startFolder(), extension());
    if (path.isEmpty())
        return;
    m_parts.files->rememberFolder(path);
    load(path);
}

Document *SessionCommands::open(const SessionTab &tab, const QString &path) const
{
    Document *document = m_parts.files->read(path, tab.encoding);
    if (document == nullptr)
        return nullptr;
    QString language = languageWith(tab.language);
    if (language.isEmpty() && tab.language == QLatin1String("User-Defined"))
        language = user_language_key::scratch;
    else if (language.isEmpty() && !tab.language.isEmpty())
        language = user_language_key::isOne(tab.language) ? tab.language : user_language_key::of(tab.language);
    // Another one than the file has by itself was chosen by the user.
    if (!language.isEmpty() && languages::exists(language) && language != document->language())
        document->setLanguage(language, true);
    document->setPinned(tab.isPinned);
    document->setTabColor(tab.tabColor);
    document->setReadOnly(tab.isReadOnly);
    if (tab.wrapsLines.has_value() && !document->wrapsLines().has_value())  // a large file has it off already
        document->setWrapsLines(*tab.wrapsLines);
    new TextPlaceRestorer(document->textArea(), tab.place);  // the text area owns it
    bookmarks::add(document->textArea(), tab.bookmarks);
    return document;
}

void SessionCommands::load(const QString &path)
{
    const QString title = tr("Load Session");
    QByteArray bytes;
    if (!readWholeFile(path, bytes)) {
        tell(title, tr("\"%1\" can't be opened.").arg(shownPath(path)), true);
        return;
    }
    const std::optional<SessionFile> session = readSession(bytes);
    if (!session.has_value()) {
        tell(title, tr("\"%1\" isn't a session file, or it is damaged.").arg(shownPath(path)), true);
        return;
    }
    m_loaded.insert(QDir::cleanPath(path));
    DocumentTabs *tabs = m_parts.tabs;
    Document *blank = tabs->count() == 1 && tabs->current()->isEmptyUnchangedNew() ? tabs->current() : nullptr;
    QStringList missing;
    std::set<const Document *> came;
    std::array<Document *, 2> current{};  // of both areas
    for (std::size_t area = 0; area < session->areas.size(); ++area) {
        const SessionFile::Area &wanted = session->areas[area];
        // The first area is never empty.
        const int place = blank != nullptr && came.empty() ? 0 : static_cast<int>(area);
        for (std::size_t index = 0; index < wanted.tabs.size(); ++index) {
            const SessionTab &tab = wanted.tabs[index];
            const QString file = isOfWindows(tab.path) || tab.path.isEmpty() ? QString() : QDir::cleanPath(QFileInfo(path).dir().absoluteFilePath(tab.path));
            Document *document = file.isEmpty() ? nullptr : m_parts.files->openDocument(file);
            if (document == nullptr) {
                if (!file.isEmpty()) {
                    const FileCommands::SizeAnswer size = m_parts.files->checkSize(file);
                    if (size == FileCommands::SizeAnswer::No)
                        continue;
                    document = size == FileCommands::SizeAnswer::Open ? open(tab, file) : nullptr;
                }
                if (document == nullptr) {
                    if (const QString name = file.isEmpty() ? tab.path : file; !name.isEmpty() && !missing.contains(name))
                        missing << name;
                    continue;
                }
                tabs->append(document, place);
                came.insert(document);
                m_parts.files->tellOpened(file);
            } else if (area == 1 && came.contains(document) && !tabs->isCloned(document) && tabs->textAreaOf(document, 1) == nullptr) {
                tabs->addClone(document);
                if (ScintillaEditBase *second = tabs->textAreaOf(document, 1); second != nullptr) {
                    qDeleteAll(second->findChildren<TextPlaceRestorer *>(Qt::FindDirectChildrenOnly));
                    new TextPlaceRestorer(second, tab.place);
                }
            }
            if (static_cast<int>(index) == wanted.current || current[area] == nullptr)
                current[area] = document;
        }
    }
    const std::size_t inUse = current[static_cast<std::size_t>(session->areaInUse)] != nullptr ? static_cast<std::size_t>(session->areaInUse)
                                                                                                : 1 - static_cast<std::size_t>(session->areaInUse);
    for (const std::size_t area : {1 - inUse, inUse}) {
        if (current[area] == nullptr)
            continue;
        const bool isThere = tabs->textAreaOf(current[area], static_cast<int>(area)) != nullptr;
        tabs->setCurrent(current[area], isThere ? static_cast<int>(area) : -1);
    }
    if (blank != nullptr && !came.empty())
        tabs->remove(blank);
    addFolders(*session, missing);
    tabs->current()->textArea()->setFocus();
    tellMissing(title, missing);
}

void SessionCommands::addFolders(const SessionFile &session, QStringList &missing) const
{
    if (!session.roots.has_value())
        return;
    for (const SessionFile::Root &root : *session.roots) {
        if (isOfWindows(root.path) || !QDir::isAbsolutePath(root.path))
            missing << root.path;
        else if (!m_parts.workspace->tree()->roots().contains(QDir::cleanPath(root.path)))
            m_parts.workspace->addFolder(root.path, root.unfolded);
    }
    if (QDir::isAbsolutePath(session.selected) && m_parts.workspace->tree()->holds(session.selected))
        m_parts.workspace->tree()->locate(session.selected);
}

SessionFile SessionCommands::sessionNow(bool withFolders, QStringList &left) const
{
    const DocumentTabs *tabs = m_parts.tabs;
    SessionFile session;
    // A comparison has some tabs elsewhere for a while.
    const DocumentTabs::Lists lists = tabs->homeLists();
    const auto isIn = [&lists](std::size_t area, const Document *document) { return std::find(lists[area].begin(), lists[area].end(), document) != lists[area].end(); };
    session.areaInUse = lists[1].empty() ? 0 : isIn(static_cast<std::size_t>(tabs->areaInUse()), tabs->current()) ? tabs->areaInUse() : 1 - tabs->areaInUse();
    for (std::size_t area = 0; area < session.areas.size(); ++area) {
        SessionFile::Area &saved = session.areas[area];
        for (const Document *document : lists[area]) {
            if (document->isNew()) {
                if (!document->isEmptyUnchangedNew() && !left.contains(document->displayName()))
                    left << document->displayName();
                continue;
            }
            ScintillaEditBase *text = tabs->textAreaOf(document, static_cast<int>(area));
            if (text == nullptr)
                text = document->textArea();
            if (document == tabs->currentIn(static_cast<int>(area)) || (document == tabs->current() && !tabs->isCloned(document)))
                saved.current = static_cast<int>(saved.tabs.size());
            SessionTab tab;
            tab.path = document->path();
            tab.place = textPlace(text);
            tab.scrollWidth = static_cast<int>(text->send(SCI_GETSCROLLWIDTH));
            tab.language = menuTextOf(document->language());
            tab.encoding = document->encoding();
            tab.isReadOnly = document->isReadOnly();
            tab.isPinned = document->isPinned();
            tab.tabColor = document->tabColor();
            tab.wrapsLines = document->wrapsLines();
            tab.bookmarks = bookmarks::lines(text);
            saved.tabs.push_back(tab);
        }
    }
    if (withFolders) {
        const FolderTree *tree = m_parts.workspace->tree();
        session.roots.emplace();
        for (const QString &root : tree->roots())
            session.roots->push_back({root, tree->unfoldedIn(root)});
        if (const QTreeWidgetItem *row = tree->currentItem(); row != nullptr)
            session.selected = FolderTree::pathOf(row);
    }
    return session;
}

void SessionCommands::save()
{
    const QString title = tr("Save Session");
    const SessionSaveChoice choice = m_dialogs.chooseToSave(m_parts.window, m_parts.files->startFolder(), extension(), !m_parts.workspace->tree()->roots().isEmpty());
    if (choice.path.isEmpty())
        return;
    m_parts.files->rememberFolder(choice.path);
    QStringList left;
    switch (writeWholeFile(choice.path, sessionBytes(sessionNow(choice.withFolders, left)))) {
    case WriteResult::Written:
        if (!left.isEmpty())
            tell(title, tr("The session is saved without these tabs, because they have no file:") + QLatin1Char('\n') + listed(left), false);
        return;
    case WriteResult::DiskFull:
        tell(title, tr("The disk is full: the session is not saved."), true);
        return;
    case WriteResult::Failed:
        tell(title, tr("\"%1\" can't be written: the session is not saved.").arg(shownPath(choice.path)), true);
        return;
    }
}

QByteArray SessionCommands::bytesNow() const
{
    QStringList left;  // new tabs: a session has files only
    return sessionBytes(sessionNow(!m_parts.workspace->tree()->roots().isEmpty(), left));
}

void SessionCommands::writeAtClose(const QString &path, const QByteArray &bytes) const
{
    const QString title = tr("Save Session");
    switch (writeWholeFile(path, bytes)) {
    case WriteResult::Written:
        return;
    case WriteResult::DiskFull:
        tell(title, tr("The disk is full: the session is not saved."), true);
        return;
    case WriteResult::Failed:
        tell(title, tr("\"%1\" can't be written: the session is not saved.").arg(shownPath(path)), true);
        return;
    }
}

void SessionCommands::restorePrevious()
{
    if (m_parts.store == nullptr)
        return;
    DocumentTabs *tabs = m_parts.tabs;
    Document *blank = tabs->count() == 1 && tabs->current()->isEmptyUnchangedNew() ? tabs->current() : nullptr;
    const SessionStore::Restored restored = m_parts.store->restorePrevious(m_parts.files->settings());
    if (blank != nullptr && restored.count > 0)
        tabs->remove(blank);
    for (const QString &path : restored.paths)
        m_parts.files->tellOpened(path);
    tabs->current()->textArea()->setFocus();
    tellMissing(tr("Restore Previous Session"), restored.missing);
    showUsable();
}

} // namespace chrono_text
