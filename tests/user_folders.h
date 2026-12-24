// SPDX-License-Identifier: AGPL-3.0-only
//
// The folders of the user in the tests: made up, so the real settings are never read or written.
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

#include <QByteArray>
#include <QDir>
#include <QProcess>
#include <QStandardPaths>
#include <QString>

// --- Version ------------------------------------------------------------
// user_folders.h 1.2.172

// --- Version history ----------------------------------------------------
// v1.2.172: Initial release

// Where the program's files go below a home folder. On Windows both kinds are in one folder, which the system finds from USERPROFILE.
#ifdef Q_OS_WIN
#define HOME_CONFIG "home/AppData/Local"
#define HOME_DATA "home/AppData/Local"
#define CONFIG_ROOT "AppData/Local/"
#define SETTINGS_FORMAT QSettings::IniFormat
#else
#define HOME_CONFIG "home/.config"
#define HOME_DATA "home/.local/share"
#define CONFIG_ROOT ""
#define SETTINGS_FORMAT QSettings::NativeFormat
#endif

// Whether what the program writes goes where the test looks.
inline bool isMadeUp(const QString &place, const QString &folder)
{
#ifdef Q_OS_WIN
    Q_UNUSED(folder)
    return place.contains(QLatin1String("/test-home/"));  // of which the folder is a link to that of the test (below)
#else
    return place.startsWith(folder);
#endif
}

// `folder` is the home folder on Windows, and the one with the settings elsewhere: CONFIG_ROOT is between it and what the program writes.
// Windows looks up the user's folders once, at the start of a program: there CMakeLists.txt gives each test a home folder of its own, whose
// folder with the settings becomes a link to that of the test function.
inline void useConfigFolder(const QString &folder)
{
#ifdef Q_OS_WIN
    const QString wanted = folder + QStringLiteral("/AppData/Local");
    const QString link = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    if (!link.contains(QLatin1String("/test-home/")))
        qFatal("this test runs with ctest only: it would write in the folders of the user");
    QDir().mkpath(wanted);
    if (!QDir().rmdir(link))
        QDir(link).removeRecursively();  // what an earlier run wrote
    QProcess::execute(QStringLiteral("cmd"), {QStringLiteral("/c"), QStringLiteral("mklink"), QStringLiteral("/J"), QDir::toNativeSeparators(link), QDir::toNativeSeparators(wanted)});
#else
    qputenv("XDG_CONFIG_HOME", folder.toLocal8Bit());
#endif
}

// `folder` holds "home", of which HOME_CONFIG and HOME_DATA are parts.
inline void useHomeIn(const QString &folder)
{
#ifdef Q_OS_WIN
    useConfigFolder(folder + QStringLiteral("/home"));
#else
    qputenv("HOME", (folder + QStringLiteral("/home")).toLocal8Bit());
    qputenv("XDG_CONFIG_HOME", (folder + QStringLiteral("/" HOME_CONFIG)).toLocal8Bit());
    qputenv("XDG_DATA_HOME", (folder + QStringLiteral("/" HOME_DATA)).toLocal8Bit());
#endif
}
