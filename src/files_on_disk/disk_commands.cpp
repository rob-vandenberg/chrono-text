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

#include "files_on_disk/disk_commands.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "documents/questions.h"
#include "files_on_disk/file_rename.h"
#include "files_on_disk/rename_window.h"

#include <QAction>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QPointer>

#include <algorithm>
#include <array>

// --- Version ------------------------------------------------------------
// disk_commands.cpp 1.2.172

// --- Version history ----------------------------------------------------
// v1.2.172: The characters a name can't have on Windows
// v0.2.89: Initial release

namespace chrono_text {

namespace {

// Those that need a file on disk; a tab without one can only be renamed.
constexpr std::array fileCommands{Command::ShowInFileManager, Command::OpenTerminal, Command::OpenInDefaultViewer, Command::MoveToTrash};

} // namespace

DiskCommands::DiskCommands(const Parts &parts, const std::map<Command, QAction *> &actions)
    : QObject(parts.window)
    , m_parts(parts)
    , m_actions(actions)
    , m_opener(parts.files)
{
    connect(m_parts.tabs, &DocumentTabs::currentChanged, this, &DiskCommands::showUsable);
    connect(m_parts.tabs, &DocumentTabs::documentChanged, this, &DiskCommands::showUsable);
    showUsable();
}

void DiskCommands::showUsable()
{
    const Document *document = m_parts.tabs->current();
    for (const Command command : fileCommands)
        m_actions.at(command)->setEnabled(document != nullptr && !document->isNew());
}

bool DiskCommands::run(Command command)
{
    Document *document = m_parts.tabs->current();
    if (document == nullptr)
        return false;
    const QString path = document->path();
    switch (command) {
    case Command::ShowInFileManager:
        m_opener.showInFileManager(path);
        return true;
    case Command::OpenTerminal:
        m_opener.openTerminalIn(QFileInfo(path).absolutePath());
        return true;
    case Command::OpenInDefaultViewer:
        m_opener.openInDefaultProgram(path);
        return true;
    case Command::Rename:
        rename(document);
        return true;
    case Command::MoveToTrash:
        moveToTrash(document);
        return true;
    default:
        return false;
    }
}

void DiskCommands::rename(Document *document)
{
    const QString name = document->displayName();
    // The part before the extension; a name such as ".profile" has none.
    const QString base = document->isNew() ? name : QFileInfo(name).completeBaseName();
    const QPointer<Document> open(document);  // it can be gone by then
    auto *window = new RenameWindow(name, static_cast<int>(base.isEmpty() ? name.size() : base.size()),
                                    [this, open](const QString &wanted) { return open.isNull() ? QString() : problemWith(open, wanted); },
                                    [this, open](const QString &wanted) { return open.isNull() ? QString() : renameTo(open, wanted); }, m_parts.window);
    window->show();  // it deletes itself
}

QString DiskCommands::problemWith(const Document *document, const QString &name) const
{
    if (name.trimmed().isEmpty())
        return tr("A name is needed.");
    if (document->isNew()) {
        const std::vector<Document *> all = m_parts.tabs->documents();
        const bool isTaken = std::any_of(all.begin(), all.end(), [document, &name](const Document *each) { return each != document && each->displayName() == name; });
        return isTaken ? tr("Another tab has this name.") : QString();
    }
    if (name.contains(QLatin1Char('/')))
        return tr("A name can't have a \"/\" in it.");
#ifdef Q_OS_WIN
    // No file can have these in its name there, and a "\\" would bring it to another folder.
    if (std::any_of(name.begin(), name.end(), [](QChar each) { return each < QLatin1Char(' ') || QStringLiteral("\\:*?\"<>|").contains(each); }))
        return tr("A file can't have this name.");
#endif
    constexpr int longest = 255;  // bytes
    if (name == QLatin1String(".") || name == QLatin1String("..") || QFile::encodeName(name).size() > longest)
        return tr("A file can't have this name.");
    const QString path = QFileInfo(document->path()).dir().filePath(name);
    if (isNameTaken(document->path(), path))
        return tr("\"%1\" exists already.").arg(name);
    // Its file can be gone.
    return m_parts.files->isOpen(path) ? tr("Another tab has this name.") : QString();
}

QString DiskCommands::renameTo(Document *document, const QString &name)
{
    if (document->isNew()) {
        document->setGivenName(name);
        return {};
    }
    const QString path = QFileInfo(document->path()).dir().filePath(name);
    switch (renameFile(document->path(), path)) {
    case RenameResult::Done:
        m_parts.files->takeRenamed(document, path);
        return {};
    case RenameResult::Exists:
        return tr("\"%1\" exists already.").arg(name);
    case RenameResult::Gone:
        return tr("The file \"%1\" doesn't exist any more.").arg(document->path());
    case RenameResult::Failed:
        break;
    }
    return tr("The file can't be renamed. Perhaps you may not change its folder, or the disk doesn't allow this name.");
}

void DiskCommands::moveToTrash(Document *document)
{
    const QString path = document->path();
    const auto tell = [this](const QString &text) {
        Question problem;
        problem.kind = Question::Kind::Error;
        problem.title = tr("Move to Trash");
        problem.text = text;
        m_parts.files->askQuestion(problem);
    };
    if (!QFileInfo(path).isSymLink() && !QFileInfo::exists(path)) {
        tell(tr("The file \"%1\" doesn't exist any more.").arg(path));
        return;
    }
    Question question;
    question.title = tr("Move to Trash");
    question.text = tr("Move \"%1\" to the trash?").arg(document->displayName());
    if (document->isUnsaved())
        question.text += QLatin1Char('\n') + tr("The changes you didn't save are lost.");
    question.answers = {Answer::Yes, Answer::Cancel};
    question.defaultAnswer = Answer::Cancel;
    const QPointer<Document> open(document);
    if (m_parts.files->askQuestion(question) != Answer::Yes || open.isNull())
        return;
    if (!m_opener.desktop().moveToTrash(path)) {
        tell(tr("\"%1\" can't be moved to the trash. Perhaps its drive has no trash, or you may not change its folder. The file is still there.").arg(path));
        return;
    }
    m_parts.files->removeTrashed(document);
}

} // namespace chrono_text
