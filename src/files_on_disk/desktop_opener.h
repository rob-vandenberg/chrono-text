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

#include "files_on_disk/desktop_programs.h"

#include <QCoreApplication>
#include <QString>

#include <utility>

// --- Version ------------------------------------------------------------
// desktop_opener.h 1.2.160

// --- Version history ----------------------------------------------------
// v1.2.160: Files with clear names and places
// v0.2.89: Initial release

namespace chrono_text {

class FileCommands;

// Hands files and folders to the programs of the desktop, and tells when that isn't possible.
class DesktopOpener
{
    Q_DECLARE_TR_FUNCTIONS(DesktopOpener)

public:
    explicit DesktopOpener(FileCommands *files);

    void setDesktop(Desktop desktop) { m_desktop = std::move(desktop); }
    const Desktop &desktop() const { return m_desktop; }

    // In the program the desktop has for it. A program or a script asks first; nothing opens when that program is this one.
    void openInDefaultProgram(const QString &path) const;
    void showInFileManager(const QString &path) const;
    void openTerminalIn(const QString &folder) const;

private:
    void tell(const QString &title, const QString &text) const;

    FileCommands *m_files;
    Desktop m_desktop;
};

} // namespace chrono_text
