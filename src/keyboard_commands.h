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

#include "shared/sections_window/pages/c_keyboard_shortcuts_section.h"

#include <QHash>
#include <QObject>
#include <QSet>

#include <vector>

class QAction;
class QMenu;
class QMenuBar;
class QSettings;

// --- Version ------------------------------------------------------------
// keyboard_commands.h 0.0.31

// --- Version history ----------------------------------------------------
// v0.0.31: Initial release

namespace chrono_text {

// Marks a menu item as working: it can have a key. `source` is its untranslated text, unless it has it already.
void markWorking(QAction *action, const QString &source = QString());

// Every working command of Chrono Text with its keys: the menus' commands first, then the keys of the UI scaling, then
// the text area's own commands. Takes the user's keys from the settings and puts them in use. All of them work in the
// same window, so no two ever share a key.
class KeyboardCommands : public QObject, public CShortcutProgram
{
    Q_OBJECT

public:
    KeyboardCommands(QMenuBar *menuBar, const QList<QAction *> &scaleActions, QSettings *settings);

    QList<Action> actions() const override;
    QList<QKeySequence> keys(const QString &id) const override;
    QList<QKeySequence> defaultKeys(const QString &id) const override;
    void setKeys(const Keys &keys) override;
    void saveKeys() override;
    // Keys that type text, and Alt with the letter of a menu in the menu bar.
    bool isReserved(const QKeySequence &key) const override;
    bool isSameKey(const QKeySequence &a, const QKeySequence &b) const override;

private:
    struct Entry {
        QString id;
        QAction *action = nullptr;    // a menu item or a key of the UI scaling
        int message = 0;              // else a command of the text area
        const char *name = nullptr;   // of a command of the text area
        QList<QMenu *> menus;         // the menus it lies in, from the menu bar
        QList<QKeySequence> defaults;
        QList<QKeySequence> keys;
    };
    struct Unbuilt {
        QAction *action;
        QList<QKeySequence> defaults;
    };

    void collect(QMenu *menu, QList<QMenu *> menus, const QString &path);
    void add(Entry entry);
    void load();
    void apply();
    const Entry *find(const QString &id) const;

    QMenuBar *m_menuBar;
    QSettings *m_settings;
    std::vector<Entry> m_entries;
    QHash<QString, std::size_t> m_byId;
    std::vector<Unbuilt> m_unbuilt;  // greyed items, whose key is only shown
};

} // namespace chrono_text
