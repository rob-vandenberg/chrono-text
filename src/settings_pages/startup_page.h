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

class QCheckBox;
class QSpinBox;

// --- Version ------------------------------------------------------------
// startup_page.h 0.1.57

// --- Version history ----------------------------------------------------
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

protected:
    void show(const FileSettings &files) override;
    void read(FileSettings &files) const override;
    void showUsable() override;

private:
    void openCopies();

    QCheckBox *m_reopen;
    QCheckBox *m_restore;
    QSpinBox *m_seconds;
    QLineEdit *m_copies;
    QPushButton *m_openCopies;
    QCheckBox *m_unreachable;
    QCheckBox *m_newFile;
};

} // namespace chrono_text
