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

#include "files_on_disk/desktop_programs.h"

#include "files_on_disk/terminal.h"

#include <QCoreApplication>
#include <QDesktopServices>
#include <QFile>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>
#include <QMimeDatabase>
#include <QUrl>
#ifndef Q_OS_WIN
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#endif

#include <algorithm>
#include <array>

// --- Version ------------------------------------------------------------
// files_on_disk/desktop_programs.cpp 1.2.172

// --- Version history ----------------------------------------------------
// v1.2.172: No DBus on Windows
// v1.2.160: Files with clear names and places
// v0.2.89: The terminal, the trash and the program of a file
// v0.2.85: Tells a program file from a document
// v0.2.76: Initial release

namespace chrono_text {

namespace {

void openFolderOf(const QString &path)
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absolutePath()));
}

#ifdef Q_OS_WIN

// The file isn't selected yet (step 38, part B).
void showFile(const QString &path)
{
    openFolderOf(path);
}

#else

// The way every file manager for Linux is asked; one that doesn't know it only shows the folder.
void showFile(const QString &path)
{
    QDBusMessage message = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.FileManager1"), QStringLiteral("/org/freedesktop/FileManager1"),
                                                          QStringLiteral("org.freedesktop.FileManager1"), QStringLiteral("ShowItems"));
    message << QStringList(QUrl::fromLocalFile(path).toString(QUrl::FullyEncoded)) << QString();
    auto *answer = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(message), QCoreApplication::instance());
    QObject::connect(answer, &QDBusPendingCallWatcher::finished, answer, [path](QDBusPendingCallWatcher *finished) {
        if (QDBusPendingReply<>(*finished).isError())
            openFolderOf(path);
        finished->deleteLater();
    });
}

#endif

// Asked from the tool every desktop has for it; empty when it doesn't know.
QString programFor(const QString &path)
{
    const QMimeType type = QMimeDatabase().mimeTypeForFile(path);
    QStringList names = type.parentMimeTypes();
    names.prepend(type.name());
    for (const QString &name : names) {
        QProcess question;
        question.start(QStringLiteral("xdg-mime"), {QStringLiteral("query"), QStringLiteral("default"), name});
        constexpr int longest = 2000;  // milliseconds
        if (!question.waitForFinished(longest)) {
            question.kill();
            question.waitForFinished(longest);
            return {};
        }
        if (const QString found = QString::fromLocal8Bit(question.readAllStandardOutput()).trimmed(); !found.isEmpty())
            return found;
    }
    return {};
}

bool moveToTrash(const QString &path)
{
    // Qt makes the trash itself, but not the folder it is in: a new account can be without it.
    QDir().mkpath(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation));
    return QFile::moveToTrash(path);
}

} // namespace

Desktop standardDesktop()
{
    return {.open = [](const QUrl &url) { return QDesktopServices::openUrl(url); },
            .showFile = showFile,
            .openTerminal = openTerminal,
            .moveToTrash = moveToTrash,
            .programFor = programFor};
}

bool isProgram(const QString &path)
{
    const QMimeType type = QMimeDatabase().mimeTypeForFile(path);
    constexpr std::array programs{"application/x-executable", "application/x-pie-executable", "application/x-sharedlib", "application/x-desktop", "application/vnd.appimage",
                                  "application/x-iso9660-appimage", "application/vnd.microsoft.portable-executable", "application/x-ms-dos-executable", "application/x-msdos-program",
                                  "application/x-dosexec", "application/x-msdownload", "application/x-bat", "application/x-msi", "application/java-archive", "application/x-java-archive"};
    if (std::any_of(programs.begin(), programs.end(), [&type](const char *each) { return type.inherits(QLatin1String(each)); }))
        return true;
    // Not only by its permission: on some disks every file has that one.
    QFile file(path);
    return QFileInfo(path).isExecutable() && file.open(QIODevice::ReadOnly) && file.read(2) == "#!";
}

} // namespace chrono_text
