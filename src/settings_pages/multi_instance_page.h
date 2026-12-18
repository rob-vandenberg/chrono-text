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
#include "system_tray.h"

class MainWindow;
class QButtonGroup;

// --- Version ------------------------------------------------------------
// multi_instance_page.h 0.3.128

// --- Version history ----------------------------------------------------
// v0.3.128: Initial release

namespace chrono_text {

// Window › Multi-instance: whether a start opens a window of its own, and the system tray.
class MultiInstancePage : public FilesPage
{
    Q_OBJECT

public:
    MultiInstancePage(FileCommands &files, QSettings &settings, MainWindow &window);

    // In the order of FileSettings::Instances.
    QButtonGroup *instancesChoice() const { return m_instances; }
    // In the order of TrayUse.
    QButtonGroup *trayChoice() const { return m_tray; }

    // The system tray is no file setting: the page keeps it itself.
    bool hasChanges() const override;
    void save() override;
    void revert() override;
    void restoreDefaults() override;
    void write(QSettings &settings) const override;
    void load(const QSettings &settings) override;

protected:
    void show(const FileSettings &files) override;
    void read(FileSettings &files) const override;

private:
    void showTray(TrayUse use);
    void takeTray();

    MainWindow &m_window;
    QButtonGroup *m_instances;
    QButtonGroup *m_tray;
    TrayUse m_savedTray;
    bool m_isShowingTray = false;  // the tray choice is being filled
};

} // namespace chrono_text
