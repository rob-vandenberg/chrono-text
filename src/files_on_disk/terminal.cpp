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

#include <QFileInfo>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>

#include <algorithm>
#include <array>

// --- Version ------------------------------------------------------------
// terminal.cpp 0.2.89

// --- Version history ----------------------------------------------------
// v0.2.89: Initial release

namespace chrono_text {

namespace {

struct Known {
    const char *program;
    const char *desktop;  // of which it is the own terminal; empty: of none
    const char *option;   // that names the folder, the last one when there are more; empty: it starts in the folder it is started from
};

constexpr std::array knownTerminals{
    Known{"konsole", "KDE", "--workdir"},
    Known{"ptyxis", "GNOME", "--new-window --working-directory"},
    Known{"kgx", "GNOME", "--working-directory"},
    Known{"gnome-terminal", "GNOME", "--working-directory"},
    Known{"xfce4-terminal", "XFCE", "--working-directory"},
    Known{"mate-terminal", "MATE", "--working-directory"},
    Known{"lxterminal", "LXDE", "--working-directory"},
    Known{"qterminal", "LXQT", ""},
    Known{"deepin-terminal", "DEEPIN", ""},
    Known{"tilix", "", "--working-directory"},
    Known{"alacritty", "", ""},
    Known{"kitty", "", ""},
    Known{"foot", "", ""},
    Known{"xterm", "", ""},
};

QStringList folderOption(const QString &program, const QString &folder)
{
    const QString name = QFileInfo(program).fileName();
    const auto known = std::find_if(knownTerminals.begin(), knownTerminals.end(), [&name](const Known &each) { return name == QLatin1String(each.program); });
    if (known == knownTerminals.end() || *known->option == '\0')
        return {};
    QStringList options = QString::fromLatin1(known->option).split(QLatin1Char(' '));
    options.last() += QLatin1Char('=') + folder;
    return options;
}

// What the user wrote as a command, such as "konsole --profile mine".
void addWritten(std::vector<TerminalCommand> &all, const QString &written, const QString &folder)
{
    QStringList parts = QProcess::splitCommand(written);
    if (parts.isEmpty())
        return;
    const QString program = parts.takeFirst();
    all.push_back({program, folderOption(program, folder) + parts});
}

} // namespace

std::vector<TerminalCommand> terminalCommands(const QString &folder)
{
    std::vector<TerminalCommand> all;
    const QStringList desktops = qEnvironmentVariable("XDG_CURRENT_DESKTOP").toUpper().split(QLatin1Char(':'), Qt::SkipEmptyParts);
    addWritten(all, QStringLiteral("xdg-terminal-exec"), folder);
    addWritten(all, qEnvironmentVariable("TERMINAL"), folder);
    if (desktops.contains(QLatin1String("KDE"))) {
        const QSettings desktop(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/kdeglobals"), QSettings::IniFormat);
        addWritten(all, desktop.value(QStringLiteral("TerminalApplication")).toString(), folder);  // General, the group without a name here
    }
    const auto add = [&all, &folder](const Known &each) {
        const QString program = QLatin1String(each.program);
        all.push_back({program, folderOption(program, folder)});
    };
    for (const Known &each : knownTerminals) {
        if (desktops.contains(QLatin1String(each.desktop)))
            add(each);
    }
    addWritten(all, QStringLiteral("x-terminal-emulator"), folder);  // the one chosen on Debian and its relatives
    for (const Known &each : knownTerminals) {
        if (!desktops.contains(QLatin1String(each.desktop)))
            add(each);
    }
    return all;
}

bool openTerminal(const QString &folder)
{
    const std::vector<TerminalCommand> all = terminalCommands(folder);
    return std::any_of(all.begin(), all.end(), [&folder](const TerminalCommand &each) {
        const QString program = QStandardPaths::findExecutable(each.program);
        if (program.isEmpty())
            return false;
        QProcess process;
        process.setProgram(program);
        process.setArguments(each.arguments);
        process.setWorkingDirectory(folder);
        // Nothing of it belongs in the output of this program.
        process.setStandardOutputFile(QProcess::nullDevice());
        process.setStandardErrorFile(QProcess::nullDevice());
        return process.startDetached();
    });
}

} // namespace chrono_text
