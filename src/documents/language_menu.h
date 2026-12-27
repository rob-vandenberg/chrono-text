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

#include <QObject>
#include <QString>

#include <map>
#include <utility>
#include <vector>

class QAction;
class QActionGroup;
class QMenu;
class QMenuBar;

// --- Version ------------------------------------------------------------
// language_menu.h 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: The languages of the user stand at the end
// v0.1.56: The languages it shows, in submenus or in one list
// v0.1.46: Gives its menu
// v0.0.16: Initial release

namespace chrono_text {

class DocumentTabs;

// The Language menu's items: choosing one gives the current tab that language for good, and the current tab's
// language has the radio mark.
class LanguageMenu : public QObject
{
    Q_OBJECT

public:
    LanguageMenu(QMenuBar *menuBar, DocumentTabs *tabs);

    // The Language menu itself.
    QMenu *menu() const { return m_menu; }
    // The languages left out by their keys, and whether the others stand in a submenu per letter or in one list. A language
    // left out keeps its key.
    void setLook(const QStringList &hidden, bool isCompact);
    // The item of the language with this key; null when there is none.
    QAction *action(const QString &name) const;

private:
    void showMark();
    // The languages that the user made, below "User-Defined".
    void showUserLanguages();
    void addItem(const QString &name, QAction *action);
    // The items of the menu above its last line, in its order: a language, or a letter with its languages.
    struct Place {
        QAction *item;
        std::vector<std::pair<QString, QAction *>> languages;
        bool isLetter;
    };

    DocumentTabs *m_tabs;
    QMenu *m_menu = nullptr;
    QActionGroup *m_group;
    std::map<QString, QAction *> m_actions;
    std::vector<Place> m_places;
    std::vector<QAction *> m_userItems;
    QAction *m_after = nullptr;  // what stands below the languages
};

} // namespace chrono_text
