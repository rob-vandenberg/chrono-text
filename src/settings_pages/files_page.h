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

#include "documents/file_settings.h"
#include "settings_pages/settings_page.h"

#include <functional>

class QSettings;

// --- Version ------------------------------------------------------------
// files_page.h 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v0.2.92: Choosing a folder
// v0.1.66: Import and Export
// v0.1.55: Initial release

namespace chrono_text {

class FileCommands;

// A page of Preferences › Files with settings that work. The pages share FileSettings; each shows and changes its own part.
class FilesPage : public SettingsPage
{
    Q_OBJECT

public:
    FilesPage(const char *title, const QStringList &otherNames, FileCommands &files, QSettings &settings);

    bool hasChanges() const override;
    void save() override;
    void revert() override;
    void restoreDefaults() override;
    void write(QSettings &settings) const override;
    void load(const QSettings &settings) override;

protected:
    // This page's part of the settings, to its controls and from them.
    virtual void show(const FileSettings &files) = 0;
    virtual void read(FileSettings &files) const = 0;
    // Greys what does not count now.
    virtual void showUsable() {}

    // Once, after the controls are made and before they are connected to take().
    void showInUse();
    void take();
    FileCommands &files() const { return m_files; }
    // Asks for a folder, from this one on; empty when cancelled. `title`: a text of the page.
    QString chooseFolder(const char *title, const QString &start);
    // Takes a change that was kept elsewhere: it is no change of this page.
    void takeKept(const std::function<void(FileSettings &)> &change);

private:
    void use(const FileSettings &files);
    FileSettings withOwnPart(FileSettings files) const;

    FileCommands &m_files;
    QSettings &m_settings;
    FileSettings m_saved;
    bool m_isShowing = false;  // the controls are being filled
};

} // namespace chrono_text
