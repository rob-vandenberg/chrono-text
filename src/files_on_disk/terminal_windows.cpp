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

#include "files_on_disk/terminal.h"

#include <QDir>
#include <QProcess>

#include <windows.h>

#include <algorithm>

// --- Version ------------------------------------------------------------
// terminal_windows.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Initial release: Windows

namespace chrono_text {

std::vector<TerminalCommand> terminalCommands(const QString &folder)
{
    // For Windows Terminal a ";" starts another command.
    QString place = QDir::toNativeSeparators(folder);
    place.replace(QLatin1Char(';'), QStringLiteral("\\;"));
    // The others start in the folder they are started from.
    return {{QStringLiteral("wt.exe"), {QStringLiteral("-d"), place}}, {QStringLiteral("pwsh.exe"), {}}, {QStringLiteral("powershell.exe"), {}}, {QStringLiteral("cmd.exe"), {}}};
}

bool openTerminal(const QString &folder)
{
    const std::vector<TerminalCommand> all = terminalCommands(folder);
    return std::any_of(all.begin(), all.end(), [&folder](const TerminalCommand &each) {
        QProcess process;
        process.setProgram(each.program);
        process.setArguments(each.arguments);
        process.setWorkingDirectory(QDir::toNativeSeparators(folder));
        // Qt starts a program without a window for its text, and that window is what was asked.
        process.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments *start) {
            start->flags &= ~static_cast<unsigned long>(CREATE_NO_WINDOW | DETACHED_PROCESS);
            start->flags |= CREATE_NEW_CONSOLE;
            start->startupInfo->dwFlags &= ~static_cast<unsigned long>(STARTF_USESTDHANDLES);
        });
        return process.startDetached();
    });
}

} // namespace chrono_text
