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
#pragma once

#include <QString>
#include <QStringList>

#include <utility>

// --- Version ------------------------------------------------------------
// file_types_windows.h 1.3.182

// --- Version history ----------------------------------------------------
// v1.3.182: Initial release: an extension is taken over and given back

namespace chrono_text {

// Which program Windows opens the files of an extension with, and taking an extension over for Chrono Text, for this user only. An extension is
// written without its dot. What the user chose in Windows itself always wins and is never touched: only the ordinary default is changed, and
// the program that was the default before is kept, to give the extension back.
class FileTypesOfWindows
{
public:
    // The names in the registry; a test has its own.
    struct Names {
        QString document = QStringLiteral("ChronoText.Document");
        QString application = QStringLiteral("Applications\\chrono-text.exe");  // chosen with "Open with", among all programs
        QString formerPrograms = QStringLiteral("Software\\Chrono Text\\Former programs");  // under HKEY_CURRENT_USER
        QString choices = QStringLiteral("Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\FileExts");  // the user's own; only read
    };
    struct State {
        bool isOurs = false;    // Chrono Text is the default, or was chosen by the user
        bool isChosen = false;  // by the user in Windows: only Windows can change it
        QString program;        // the name of the program that opens it, such as "Notepad"; empty when nobody chose or set one
    };

    FileTypesOfWindows() = default;
    explicit FileTypesOfWindows(Names names) : m_names(std::move(names)) {}
    virtual ~FileTypesOfWindows() = default;
    Q_DISABLE_COPY_MOVE(FileTypesOfWindows)

    // Whether Windows knows Chrono Text: the setup tells it.
    virtual bool isInstalled() const;
    virtual State stateOf(const QString &extension) const;
    // False when one of them could not be written; the others are done.
    virtual bool change(const QStringList &taken, const QStringList &givenBack);
    // Every extension that was taken over, for the uninstall.
    bool giveAllBack();

private:
    bool take(const QString &extension) const;
    bool giveBack(const QString &extension) const;

    Names m_names;
};

} // namespace chrono_text
