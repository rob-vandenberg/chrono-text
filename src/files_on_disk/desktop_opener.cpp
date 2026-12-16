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

#include "files_on_disk/desktop_opener.h"

#include "documents/file_commands.h"
#include "documents/questions.h"

#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QUrl>

// --- Version ------------------------------------------------------------
// desktop_opener.cpp 0.2.89

// --- Version history ----------------------------------------------------
// v0.2.89: Initial release

namespace chrono_text {

DesktopOpener::DesktopOpener(FileCommands *files)
    : m_files(files)
    , m_desktop(standardDesktop())
{
}

void DesktopOpener::tell(const QString &title, const QString &text) const
{
    Question question;
    question.kind = Question::Kind::Error;
    question.title = title;
    question.text = text;
    m_files->askQuestion(question);
}

void DesktopOpener::openInDefaultProgram(const QString &path) const
{
    const QString title = tr("Open in Default Program");
    if (!QFileInfo::exists(path)) {
        tell(title, tr("\"%1\" doesn't exist.").arg(path));
        return;
    }
    if (m_desktop.programFor && m_desktop.programFor(path) == QGuiApplication::desktopFileName() + QStringLiteral(".desktop")) {
        Question question;
        question.kind = Question::Kind::Information;
        question.title = title;
        question.text = tr("Chrono Text is the program your desktop uses for \"%1\".").arg(QFileInfo(path).fileName());
        m_files->askQuestion(question);
        return;
    }
    if (isProgram(path)) {
        Question question;
        question.kind = Question::Kind::Warning;
        question.title = title;
        question.text = tr("\"%1\" is a program: opening it can start it.\nOpen it?").arg(path);
        question.answers = {Answer::Yes, Answer::No};
        question.defaultAnswer = Answer::No;
        if (m_files->askQuestion(question) != Answer::Yes)
            return;
    }
    if (!m_desktop.open(QUrl::fromLocalFile(path)))
        tell(title, tr("\"%1\" can't be opened.").arg(path));
}

void DesktopOpener::showInFileManager(const QString &path) const
{
    const QString title = tr("Open in File Manager");
    const QFileInfo info(path);
    if (info.isDir()) {
        if (!m_desktop.open(QUrl::fromLocalFile(path)))
            tell(title, tr("\"%1\" can't be opened.").arg(path));
    } else if (info.dir().exists()) {
        m_desktop.showFile(path);
    } else {
        tell(title, tr("The folder \"%1\" doesn't exist.").arg(info.absolutePath()));
    }
}

void DesktopOpener::openTerminalIn(const QString &folder) const
{
    const QString title = tr("Open in Terminal");
    if (!QFileInfo(folder).isDir())
        tell(title, tr("The folder \"%1\" doesn't exist.").arg(folder));
    else if (!m_desktop.openTerminal(folder))
        tell(title, tr("No terminal was found on this computer."));
}

} // namespace chrono_text
