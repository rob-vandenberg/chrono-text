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

#include "view/browsers.h"

#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QStandardPaths>

// --- Version ------------------------------------------------------------
// browsers.cpp 0.2.81

// --- Version history ----------------------------------------------------
// v0.2.81: Initial release

namespace chrono_text {

namespace {

QString programOf(Browser browser)
{
    const QStringList names = browser == Browser::Firefox
        ? QStringList{QStringLiteral("firefox"), QStringLiteral("firefox-esr"), QStringLiteral("org.mozilla.firefox")}
        : QStringList{QStringLiteral("google-chrome"), QStringLiteral("google-chrome-stable"), QStringLiteral("chromium"), QStringLiteral("chromium-browser"),
                      QStringLiteral("com.google.Chrome"), QStringLiteral("org.chromium.Chromium")};
    // Where the computer looks for programs, and where the desktop's own stores put them.
    const QStringList stores{QStringLiteral("/snap/bin"), QStringLiteral("/var/lib/flatpak/exports/bin"), QDir::homePath() + QStringLiteral("/.local/share/flatpak/exports/bin")};
    for (const QString &name : names) {
        for (const QStringList &folders : {QStringList(), stores}) {
            if (const QString program = QStandardPaths::findExecutable(name, folders); !program.isEmpty())
                return program;
        }
    }
    return {};
}

// Empty when the desktop doesn't say.
QString commandOfDefault()
{
    QProcess asked;
    asked.start(QStringLiteral("xdg-settings"), {QStringLiteral("get"), QStringLiteral("default-web-browser")});
    constexpr int longest = 3000;  // milliseconds
    if (!asked.waitForFinished(longest))
        return {};
    const QString name = QString::fromLocal8Bit(asked.readAllStandardOutput()).trimmed();
    if (name.isEmpty())
        return {};
    QFile file(QStandardPaths::locate(QStandardPaths::ApplicationsLocation, name));
    if (file.fileName().isEmpty() || !file.open(QIODevice::ReadOnly))
        return {};
    bool isEntry = false;
    while (!file.atEnd()) {
        const QString line = QString::fromUtf8(file.readLine()).trimmed();
        if (line.startsWith(QLatin1Char('[')))
            isEntry = line == QLatin1String("[Desktop Entry]");
        else if (isEntry && line.startsWith(QLatin1String("Exec=")))
            return line.section(QLatin1Char('='), 1);
    }
    return {};
}

bool openIn(Browser browser, const QUrl &url)
{
    if (browser != Browser::Default)
        return QProcess::startDetached(programOf(browser), {url.toString(QUrl::FullyEncoded)});
    // Not the program for this kind of file, which for a text is an editor.
    QStringList command = browserCommand(commandOfDefault(), url);
    if (!command.isEmpty()) {
        const QString program = command.takeFirst();
        if (QProcess::startDetached(program, command))
            return true;
    }
    return QDesktopServices::openUrl(url);
}

} // namespace

QStringList browserCommand(const QString &exec, const QUrl &url)
{
    QStringList command = QProcess::splitCommand(exec);
    if (command.isEmpty())
        return {};
    const QString address = url.toString(QUrl::FullyEncoded);
    bool hasAddress = false;
    for (qsizetype at = 1; at < command.size(); ++at) {
        QString &part = command[at];
        if (part == QLatin1String("%u") || part == QLatin1String("%U") || part == QLatin1String("%f") || part == QLatin1String("%F")) {
            part = address;
            hasAddress = true;
        } else if (part.size() == 2 && part.startsWith(QLatin1Char('%'))) {
            command.removeAt(at--);  // the icon, the name and the like
        }
    }
    if (!hasAddress)
        command.append(address);
    return command;
}

Browsers standardBrowsers()
{
    return {.isInstalled = [](Browser browser) { return browser == Browser::Default || !programOf(browser).isEmpty(); }, .open = openIn};
}

} // namespace chrono_text
