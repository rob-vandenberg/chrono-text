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
// opening_page.h 0.2.92

// --- Version history ----------------------------------------------------
// v0.2.92: Dropping a folder
// v0.2.90: The extension of session files works
// v0.2.85: Follow symbolic links in Folder as Workspace
// v0.1.57: Save As starts with All types
// v0.1.55: Initial release

namespace chrono_text {

// Files › Opening and saving.
class OpeningPage : public FilesPage
{
    Q_OBJECT

public:
    OpeningPage(FileCommands &files, QSettings &settings);

    QButtonGroup *folderChoice() const { return m_startFolder; }
    QLineEdit *folderField() const { return m_folder; }
    QPushButton *browseButton() const { return m_browse; }
    QButtonGroup *watchChoice() const { return m_watch; }
    QCheckBox *droppedBox() const { return m_dropped; }
    QCheckBox *reloadBox() const { return m_reload; }
    QCheckBox *lastLineBox() const { return m_lastLine; }
    QCheckBox *detectBox() const { return m_detect; }
    QCheckBox *allTypesBox() const { return m_allTypes; }
    QCheckBox *linksBox() const { return m_links; }
    QLineEdit *sessionField() const { return m_session; }
    QCheckBox *saveAllBox() const { return m_saveAll; }

protected:
    void show(const FileSettings &files) override;
    void read(FileSettings &files) const override;
    void showUsable() override;

private:
    void takeKeptSaveAll();
    void browse();

    QButtonGroup *m_startFolder;
    QLineEdit *m_folder;
    QPushButton *m_browse;
    QButtonGroup *m_watch;
    QCheckBox *m_dropped;
    QCheckBox *m_reload;
    QCheckBox *m_lastLine;
    QCheckBox *m_detect;
    QCheckBox *m_saveAll;
    QCheckBox *m_allTypes;
    QCheckBox *m_links;
    QLineEdit *m_session;
};

} // namespace chrono_text
