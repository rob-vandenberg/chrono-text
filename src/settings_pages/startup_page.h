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
// startup_page.h 0.3.126

// --- Version history ----------------------------------------------------
// v0.3.126: More than one instance
// v0.2.93: The folder of the settings
// v0.1.57: The folder of the copies
// v0.1.55: Initial release

namespace chrono_text {

// Files › Startup: what comes back at the next start.
class StartupPage : public FilesPage
{
    Q_OBJECT

public:
    StartupPage(FileCommands &files, QSettings &settings, const QString &copiesFolder);

    QCheckBox *reopenBox() const { return m_reopen; }
    QCheckBox *restoreBox() const { return m_restore; }
    QSpinBox *secondsBox() const { return m_seconds; }
    QLineEdit *copiesField() const { return m_copies; }
    QPushButton *openCopiesButton() const { return m_openCopies; }
    QCheckBox *unreachableBox() const { return m_unreachable; }
    QCheckBox *newFileBox() const { return m_newFile; }
    QButtonGroup *instancesChoice() const { return m_instances; }
    QCheckBox *otherFolderBox() const { return m_isElsewhere; }
    QLineEdit *settingsFolderField() const { return m_settingsFolder; }

    // The folder of the settings is no setting in the file itself: it counts for this computer only.
    bool hasChanges() const override;
    void save() override;
    void revert() override;
    void restoreDefaults() override;

protected:
    void show(const FileSettings &files) override;
    void read(FileSettings &files) const override;
    void showUsable() override;

private:
    void openCopies();
    void showSettingsFolder(const QString &folder);
    // Empty: that of this computer.
    QString wantedFolder() const;
    void saveSettingsFolder();

    QCheckBox *m_reopen;
    QCheckBox *m_restore;
    QSpinBox *m_seconds;
    QLineEdit *m_copies;
    QPushButton *m_openCopies;
    QButtonGroup *m_instances;
    QCheckBox *m_unreachable;
    QCheckBox *m_newFile;
    QCheckBox *m_isElsewhere;
    QLineEdit *m_settingsFolder;
    QPushButton *m_browse;
    QString m_savedFolder;
};

} // namespace chrono_text
