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

#include "settings_pages/files_section.h"

#include "documents/file_commands.h"
#ifdef Q_OS_WIN
#include "files_on_disk/default_apps_windows.h"
#include "files_on_disk/file_types_windows.h"
#include "settings_pages/file_types_page_windows.h"
#else
#include "files_on_disk/file_associations.h"
#include "settings_pages/file_types_page.h"
#endif
#include "main_window.h"
#include "settings_pages/backup_page.h"
#include "settings_pages/large_files_page.h"
#include "settings_pages/new_files_page.h"
#include "settings_pages/opening_page.h"
#include "settings_pages/recent_files_page.h"
#include "settings_pages/startup_page.h"
#include "chrono/sections_window/c_settings_window.h"

#ifdef Q_OS_WIN
#include <memory>
#endif

// --- Version ------------------------------------------------------------
// files_section.cpp 1.3.182

// --- Version history ----------------------------------------------------
// v1.3.182: File types on Windows with tick boxes that work
// v1.2.174: The page File types of Windows
// v1.2.160: Files with clear names and places
// v1.0.133: Uses the Chrono C++ library
// v0.2.93: File types work
// v0.2.92: Backup and Large files work
// v0.1.57: The sub-section File types; the folder of the copies
// v0.1.55: Initial release

namespace chrono_text {

void addFilesPages(CSettingsWindow &window, MainWindow &mainWindow, QSettings &settings)
{
    FileCommands &files = *mainWindow.fileCommands();
    const int section = window.addSection(new SettingsPage(QT_TRANSLATE_NOOP("Settings", "Files")));
    window.addSection(new StartupPage(files, settings, mainWindow.backupFolder()), section);
    window.addSection(new OpeningPage(files, settings), section);
    window.addSection(new NewFilesPage(files, settings), section);
    window.addSection(new BackupPage(files, settings), section);
    window.addSection(new RecentFilesPage(files, settings, *mainWindow.recentFiles()), section);
    window.addSection(new LargeFilesPage(files, settings), section);
#ifdef Q_OS_WIN
    window.addSection(new WindowsFileTypesPage(files, std::make_unique<FileTypesOfWindows>(), default_apps::openPage), section);
#else
    window.addSection(new FileTypesPage(files, file_associations::tellDesktop), section);
#endif
}

} // namespace chrono_text
