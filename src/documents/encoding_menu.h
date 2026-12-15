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
// encoding_menu.h 0.1.46

// --- Version history ----------------------------------------------------
// v0.1.46: Gives its menu
// v0.0.14: Initial release

namespace chrono_text {

class DocumentTabs;
class EncodingCommands;

// Connects the Encoding menu's items to their commands, and puts the radio mark on the current tab's encoding.
class EncodingMenu : public QObject
{
    Q_OBJECT

public:
    EncodingMenu(QMenuBar *menuBar, DocumentTabs *tabs, EncodingCommands *commands);

    // The Encoding menu itself.
    QMenu *menu() const { return m_menu; }
    // The item that chooses an encoding, or converts to it; null when there is none.
    QAction *chooseAction(const QString &encoding) const;
    QAction *convertAction(const QString &encoding) const;

private:
    void showMark();

    DocumentTabs *m_tabs;
    QMenu *m_menu = nullptr;
    QActionGroup *m_group;
    std::map<QString, QAction *> m_choose;
    std::map<QString, QAction *> m_convert;
};

} // namespace chrono_text
