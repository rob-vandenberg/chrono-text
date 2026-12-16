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
#include <QPointer>
#include <QWidget>

class QKeyEvent;
class QMenuBar;

// --- Version ------------------------------------------------------------
// menu_bar_keys.h 0.2.112

// --- Version history ----------------------------------------------------
// v0.2.112: Only the comment: the letters of the windows show with Alt too
// v0.0.37: Initial release

namespace chrono_text {

class KeyboardCommands;

// Alt, or F10 when no command has it, between the text and the menu bar, and the underlined letters of the menus, which
// show only then (the owner, decision 66). Qt's menu bar does the moving itself; when it does, and when the letters show,
// is decided here. Those of buttons, boxes and labels: UnderlinedLetters.
class MenuBarKeys : public QObject
{
    Q_OBJECT

public:
    MenuBarKeys(QMenuBar *menuBar, const KeyboardCommands &commands);
    ~MenuBarKeys() override;

    bool showsLetters() const;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    bool keyPressed(const QKeyEvent &press, bool isBeforeShortcuts);
    void altReleased();
    // From the text to the menu bar; back from there, or from an open menu.
    void toggle();
    void leave();
    void leaveWithoutMenu();
    void showLetters(bool show);
    // Whether the key, pressed while the menu bar has the focus, is for the program and not for the menus.
    bool isForTheProgram(const QKeyEvent &press) const;
    bool isInMenuBar() const;

    QMenuBar *m_menuBar;
    QWidget *m_window;
    const KeyboardCommands &m_commands;
    QPointer<QWidget> m_before;  // had the focus before the menu bar
    bool m_isAltAlone = false;   // Alt is held, and nothing else was used since
    bool m_showsLetters = false;
    bool m_isFromMenus = false;  // what toggle() leaves: where the user was when the key went down
    bool m_isAltArriving = false;
    bool m_isEntering = false;
};

} // namespace chrono_text
