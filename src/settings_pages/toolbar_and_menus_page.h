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

#include "menu_bar_view.h"
#include "system_tray.h"
#include "settings_pages/settings_page.h"
#include "toolbar/toolbar_look.h"

#include <vector>

class MainWindow;
class QButtonGroup;
class QComboBox;
class QVBoxLayout;

// --- Version ------------------------------------------------------------
// toolbar_and_menus_page.h 0.2.125

// --- Version history ----------------------------------------------------
// v0.2.125: The system tray and the sounds work
// v0.2.88: The menu bar, and panels that open again
// v0.2.87: The toolbar works
// v0.1.66: Import and Export
// v0.1.54: Initial release

namespace chrono_text {

class ColorChoice;
class DocumentStatusBar;
class Toolbar;

// Window › Toolbar and menus: the toolbar, the menu bar, the status bar with its parts, the title bar, the panels that open again, the system
// tray and the sounds.
class ToolbarAndMenusPage : public SettingsPage
{
    Q_OBJECT

public:
    explicit ToolbarAndMenusPage(MainWindow &window);

    bool hasChanges() const override;
    void save() override;
    void revert() override;
    void restoreDefaults() override;
    void write(QSettings &settings) const override;
    void load(const QSettings &settings) override;

    QCheckBox *statusBarBox() const { return m_statusBarBox; }
    // Those of the right click menu of the status bar, in its order.
    const std::vector<QCheckBox *> &partBoxes() const { return m_parts; }
    QCheckBox *titleBox() const { return m_title; }
    QCheckBox *menuBarBox() const { return m_menuBarBox; }
    QCheckBox *tabButtonsBox() const { return m_tabButtonsBox; }
    // In the order of MainWindow::reopeningPanels().
    const std::vector<QCheckBox *> &panelBoxes() const { return m_panels; }
    QCheckBox *toolbarBox() const { return m_toolbarBox; }
    QButtonGroup *iconSizes() const { return m_iconSizes; }
    QButtonGroup *iconStyles() const { return m_iconStyles; }
    QButtonGroup *colorings() const { return m_colorings; }
    QComboBox *colorList() const { return m_color; }
    ColorChoice *ownColor() const { return m_ownColor; }
    // In the order of TrayUse.
    QButtonGroup *trayChoice() const { return m_tray; }
    QCheckBox *muteBox() const { return m_muteBox; }

private:
    struct Values {
        bool hasStatusBar = true;
        std::vector<bool> parts;
        bool hasShortTitle = false;
        ToolbarLook toolbar;
        MenuBarLook menuBar;
        std::vector<bool> panels;
        TrayUse tray = TrayUse::Nothing;
        bool isMuted = false;
        bool operator==(const Values &) const = default;
    };
    Values inUse() const;
    void use(const Values &values);
    void take();  // what the controls show
    void addToolbarGroup(QVBoxLayout *group);
    void takeToolbar();
    void addPanelsGroup(QVBoxLayout *group);

    MainWindow &m_window;
    DocumentStatusBar &m_statusBar;
    Toolbar &m_toolbar;
    Values m_saved;
    QCheckBox *m_statusBarBox;
    std::vector<QCheckBox *> m_parts;
    QCheckBox *m_title;
    QCheckBox *m_toolbarBox;
    QCheckBox *m_menuBarBox;
    QCheckBox *m_tabButtonsBox;
    std::vector<QCheckBox *> m_panels;
    QButtonGroup *m_iconSizes;
    QButtonGroup *m_iconStyles;
    QButtonGroup *m_colorings;
    QComboBox *m_color;
    ColorChoice *m_ownColor;
    QButtonGroup *m_tray;
    QCheckBox *m_muteBox;
    bool m_isShowing = false;  // the controls are being filled
};

} // namespace chrono_text
