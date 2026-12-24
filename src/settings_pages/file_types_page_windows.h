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

#include "settings_pages/language_list.h"
#include "settings_pages/settings_page.h"

#include <functional>

class QLabel;
class QPushButton;

// --- Version ------------------------------------------------------------
// file_types_page_windows.h 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Initial release: Windows

namespace chrono_text {

// Files › File types on Windows: which program Windows opens the files of each language with, and a button to its own Settings, the only place
// where that is chosen. So there is nothing here to save.
class WindowsFileTypesPage : public SettingsPage
{
    Q_OBJECT

public:
    explicit WindowsFileTypesPage(std::function<void()> openDefaultApps);

    QListWidget *list() const { return m_list; }
    QLabel *details() const { return m_details; }
    QPushButton *button() const { return m_button; }

    bool hasChanges() const override { return false; }
    void save() override {}
    void revert() override {}
    bool canRestoreDefaults() const override { return false; }

protected:
    void changeEvent(QEvent *event) override;
    bool event(QEvent *event) override;

private:
    void showDetails();

    LanguageList *m_list;
    QLabel *m_details;
    QPushButton *m_button;
};

} // namespace chrono_text
