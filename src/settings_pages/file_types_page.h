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

#include <QSet>

#include <functional>
#include <map>

class QLabel;

// --- Version ------------------------------------------------------------
// file_types_page.h 1.3.183

// --- Version history ----------------------------------------------------
// v1.3.183: Only the languages and extensions that work here; gray where the program isn't installed
// v0.2.93: The settings work
// v0.1.57: Initial release

namespace chrono_text {

// Files › File types: which kinds of files the desktop opens with the program. A kind can belong to several languages: their ticks go together. It is
// kept by the desktop, for this user, and not in the settings of the program. A language without any kind on this desktop isn't in the list. Where
// the program isn't installed, all languages are, and they are gray.
class FileCommands;

class FileTypesPage : public SettingsPage
{
    Q_OBJECT

public:
    // `tellDesktop`: after a change.
    FileTypesPage(FileCommands &files, std::function<void()> tellDesktop);

    QListWidget *list() const { return m_list; }
    QLabel *details() const { return m_details; }
    QListWidgetItem *rowOf(const QString &language) const;

    bool hasChanges() const override { return m_wanted != m_saved; }
    void save() override;
    void revert() override;
    // Its state is the desktop's: there is no default.
    bool canRestoreDefaults() const override { return false; }

protected:
    void showEvent(QShowEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    struct Kinds {
        QStringList extensions;  // those with a kind of text on this desktop: only they can open with the program
        QStringList kinds;
    };
    void readDesktop();
    void readLanguages();
    void showTicks();
    void showDetails();
    void take(const QListWidgetItem *item);

    FileCommands &m_files;
    std::function<void()> m_tellDesktop;
    LanguageList *m_list;
    QLabel *m_details;
    std::map<QString, Kinds> m_languages;
    bool m_isInstalled = false;
    QSet<QString> m_saved;  // the kinds that open with the program
    QSet<QString> m_wanted;
    bool m_isShowing = false;  // the ticks are being set
};

} // namespace chrono_text
