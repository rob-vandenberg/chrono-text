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

#include "files_on_disk/file_types_windows.h"
#include "settings_pages/language_list.h"
#include "settings_pages/settings_page.h"

#include <functional>
#include <map>
#include <memory>

class QLabel;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;

// --- Version ------------------------------------------------------------
// file_types_page_windows.h 1.3.183

// --- Version history ----------------------------------------------------
// v1.3.183: Every language has a tick box; an explanation about gray extensions
// v1.3.182: Tick boxes for the languages and their extensions, and three buttons for all at once
// v1.2.174: Initial release: Windows

namespace chrono_text {

class FileCommands;

// Files › File types on Windows: which extensions open with Chrono Text, for this user. A tick is what the user wants; the program beside it is
// what Windows does now. An extension of several languages is one and the same tick. What the user chose in Windows itself is gray, with an explanation: a
// button opens the page of Windows for that. A language of which all extensions are gray is gray too. It is kept by Windows, and not in the settings of the program.
class WindowsFileTypesPage : public SettingsPage
{
    Q_OBJECT

public:
    WindowsFileTypesPage(FileCommands &files, std::unique_ptr<FileTypesOfWindows> types, std::function<void()> openDefaultApps);

    QListWidget *list() const { return m_list; }
    QTreeWidget *extensions() const { return m_extensions; }
    QLabel *note() const { return m_note; }
    QLabel *explanation() const { return m_explanation; }
    QPushButton *selectAll() const { return m_all; }
    QPushButton *selectNone() const { return m_none; }
    QPushButton *selectUnused() const { return m_unused; }
    QPushButton *defaultApps() const { return m_defaultApps; }
    QListWidgetItem *rowOf(const QString &language) const;
    QTreeWidgetItem *rowOfExtension(const QString &extension) const;

    bool hasChanges() const override { return !m_changes.empty(); }
    void save() override;
    void revert() override;
    // Its state is that of Windows: there is no default.
    bool canRestoreDefaults() const override { return false; }

protected:
    bool event(QEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    using State = FileTypesOfWindows::State;

    void readWindows();
    void forgetWhatIsDone();
    bool canChange(const QString &extension) const;
    bool isWanted(const QString &extension) const;
    void want(const QString &extension, bool isWanted);
    // Goes through all extensions that can be ticked: the function says what each one gets, or leaves it.
    void wantAll(const std::function<bool(const QString &, const State &)> &wanted);
    void showAll();
    void showTicks();
    void showExtensions();
    void giveRoomForPrograms();
    void showTexts();
    void showNote();
    void showExplanation(const QStringList &extensions);

    FileCommands &m_files;
    std::unique_ptr<FileTypesOfWindows> m_types;
    LanguageList *m_list;
    QTreeWidget *m_extensions;
    QLabel *m_note;
    QLabel *m_explanation;  // why extensions are gray, and how to change that in Windows
    QPushButton *m_all;
    QPushButton *m_none;
    QPushButton *m_unused;
    QPushButton *m_defaultApps;
    std::map<QString, QStringList> m_languages;  // the extensions of each language, in small letters: Windows makes no difference
    std::map<QString, State> m_states;
    std::map<QString, bool> m_changes;  // what the user ticked or unticked and isn't applied yet
    bool m_isInstalled = false;
    bool m_isShowing = false;  // the ticks are being set
};

} // namespace chrono_text
