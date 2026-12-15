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

class QAction;
class QActionGroup;
class QMenu;
class QMenuBar;

// --- Version ------------------------------------------------------------
// language_menu.h 0.1.46

// --- Version history ----------------------------------------------------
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
    // The item of the language with this key; null when there is none.
    QAction *action(const QString &name) const;

private:
    void showMark();

    DocumentTabs *m_tabs;
    QMenu *m_menu = nullptr;
    QActionGroup *m_group;
    std::map<QString, QAction *> m_actions;
};

} // namespace chrono_text
