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

#include <functional>

class QKeyEvent;
class QMainWindow;
class QMenuBar;
class QSettings;

// --- Version ------------------------------------------------------------
// menu_bar_view.h 0.2.88

// --- Version history ----------------------------------------------------
// v0.2.88: Initial release

namespace chrono_text {

struct MenuBarLook {
    bool isShown = true;
    bool hasButtons = true;  // at its right end

    bool operator==(const MenuBarLook &) const = default;
};

// Whether the menu bar shows. Hidden, by the setting or by a mode of the window, it comes back for as long as it is in use: after Alt or
// F10, or while one of its menus is open.
class MenuBarView : public QObject
{
    Q_OBJECT

public:
    // `buttons`: what stands at the right end. `showMessage`: in the status bar, for a while.
    MenuBarView(QMainWindow *window, QWidget *buttons, std::function<void(const QString &)> showMessage, QSettings *settings);

    const MenuBarLook &look() const { return m_look; }
    void setLook(const MenuBarLook &look);
    // The first time that it is kept hidden, the status bar says how to get it back.
    void keepLook();
    static MenuBarLook kept(const QSettings &settings);
    static void write(QSettings &settings, const MenuBarLook &look);
    // Off: hidden, whatever the setting says.
    void setAllowed(bool isAllowed);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void show();
    void giveRoom();
    // Alt with the letter of a menu.
    bool opensAMenu(const QKeyEvent &press) const;

    QMainWindow *m_window;
    QMenuBar *m_menuBar;
    QWidget *m_buttons;
    std::function<void(const QString &)> m_showMessage;
    QSettings *m_settings;
    MenuBarLook m_look;
    bool m_isAllowed = true;
};

} // namespace chrono_text
