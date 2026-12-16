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

#include "settings_pages/settings_page.h"

#include <vector>

class MainWindow;

// --- Version ------------------------------------------------------------
// toolbar_and_menus_page.h 0.1.66

// --- Version history ----------------------------------------------------
// v0.1.66: Import and Export
// v0.1.54: Initial release

namespace chrono_text {

class DocumentStatusBar;

// Window › Toolbar and menus: the status bar with its parts, and the title bar.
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

private:
    struct Values {
        bool hasStatusBar = true;
        std::vector<bool> parts;
        bool hasShortTitle = false;
        bool operator==(const Values &) const = default;
    };
    Values inUse() const;
    void use(const Values &values);
    void take();  // what the controls show

    MainWindow &m_window;
    DocumentStatusBar &m_statusBar;
    Values m_saved;
    QCheckBox *m_statusBarBox;
    std::vector<QCheckBox *> m_parts;
    QCheckBox *m_title;
    bool m_isShowing = false;  // the controls are being filled
};

} // namespace chrono_text
