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

#include "file_manager.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDesktopServices>
#include <QFile>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QUrl>

#include <algorithm>
#include <array>

// --- Version ------------------------------------------------------------
// file_manager.cpp 0.2.85

// --- Version history ----------------------------------------------------
// v0.2.85: Tells a program file from a document
// v0.2.76: Initial release

namespace chrono_text {

namespace {

void openFolderOf(const QString &path)
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absolutePath()));
}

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

} // namespace

Desktop standardDesktop()
{
    return {.open = [](const QUrl &url) { return QDesktopServices::openUrl(url); }, .showFile = showFile};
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
