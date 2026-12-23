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
#include <QSystemTrayIcon>

#include <functional>

class MainWindow;
class QAction;
class QMenu;
class QSettings;

// --- Version ------------------------------------------------------------
// system_tray.h 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v0.3.130: Find in Files
// v0.2.125: Initial release

namespace chrono_text {

// What minimizing and closing the window do (Preferences › Window › Toolbar and menus › System tray), in the order of
// its choices.
enum class TrayUse { Nothing, Minimize, Close, Both };

// Chrono Text's icon in the system tray: the window hides into it, and comes back from it.
class SystemTray : public QObject
{
    Q_OBJECT

public:
    // `settings` keeps the choice; without it the choice is Nothing.
    SystemTray(MainWindow &window, QSettings *settings);
    ~SystemTray() override;

    // Whether the desktop has a system tray. Tests may answer for it.
    static bool isAvailable();
    static void setAvailability(std::function<bool()> isAvailable);

    TrayUse use() const { return m_use; }
    void setUse(TrayUse use);
    void keepUse();
    static void writeUse(QSettings &settings, TrayUse use);
    static TrayUse keptUse(const QSettings &settings);
    // What the choice does here: nothing without a system tray.
    bool minimizesToTray() const;
    bool closesToTray() const;

    // Hides the window and shows the icon.
    void hideWindow();
    // -systemtray: the window stays hidden, and the icon stays until Close Tray Icon.
    void startInTray();
    bool isIconShown() const { return m_isIconShown; }
    // The window is closing for good: the icon goes.
    void removeIcon();

    // The commands of the icon's menu, and of its clicks.
    void activate();
    void newTab();
    void newAndPaste();
    void open();
    void findInFiles();
    void closeIcon();
    QMenu *menu() const { return m_menu; }
    // Null until the icon was first shown.
    QSystemTrayIcon *icon() const { return m_icon; }

signals:
    // Close Tray Icon ended the program, whose window was hidden.
    void exited();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void showIcon();
    void clicked(QSystemTrayIcon::ActivationReason reason);
    void showWindow();

    MainWindow &m_window;
    QSettings *m_settings;
    TrayUse m_use = TrayUse::Nothing;
    QSystemTrayIcon *m_icon = nullptr;  // made when first shown
    QMenu *m_menu;
    bool m_isIconShown = false;
    bool m_isPinned = false;  // started with -systemtray
    bool m_quitsWithLastWindow = true;  // as it was before the icon came
};

} // namespace chrono_text
