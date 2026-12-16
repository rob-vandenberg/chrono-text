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
class QLineEdit;
class QPushButton;

// --- Version ------------------------------------------------------------
// backup_page.h 0.2.92

// --- Version history ----------------------------------------------------
// v0.2.92: The settings work
// v0.1.55: Initial release

namespace chrono_text {

// Files › Backup: the old version of a file, kept when it is saved.
class BackupPage : public FilesPage
{
    Q_OBJECT

public:
    BackupPage(FileCommands &files, QSettings &settings);

    QButtonGroup *kindChoice() const { return m_kind; }
    QCheckBox *ownFolderBox() const { return m_hasFolder; }
    QLineEdit *folderField() const { return m_folder; }
    QPushButton *browseButton() const { return m_browse; }

protected:
    void show(const FileSettings &files) override;
    void read(FileSettings &files) const override;
    void showUsable() override;

private:
    QButtonGroup *m_kind;
    QCheckBox *m_hasFolder;
    QLineEdit *m_folder;
    QPushButton *m_browse;
};

} // namespace chrono_text
