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

#include "settings_pages/files_page.h"

class QButtonGroup;
class QCheckBox;
class QSpinBox;

// --- Version ------------------------------------------------------------
// recent_files_page.h 0.1.55

// --- Version history ----------------------------------------------------
// v0.1.55: Initial release

namespace chrono_text {

class RecentFiles;

// Files › Recent files: the list of closed files in the File menu.
class RecentFilesPage : public FilesPage
{
    Q_OBJECT

public:
    RecentFilesPage(FileCommands &files, QSettings &settings, RecentFiles &recent);
    void save() override;  // a lower number forgets files only now
    QSpinBox *countBox() const { return m_count; }
    QCheckBox *submenuBox() const { return m_submenu; }
    QButtonGroup *shownChoice() const { return m_shown; }
    QSpinBox *lengthBox() const { return m_length; }
    QCheckBox *checkBox() const { return m_check; }

protected:
    void show(const FileSettings &files) override;
    void read(FileSettings &files) const override;
    void showUsable() override;

private:
    RecentFiles &m_recent;
    QSpinBox *m_count;
    QCheckBox *m_submenu;
    QButtonGroup *m_shown;
    QSpinBox *m_length;
    QCheckBox *m_check;
};

} // namespace chrono_text
