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

#include "documents/tab_settings.h"
#include "settings_pages/settings_page.h"

class QSettings;

// --- Version ------------------------------------------------------------
// tabs_page.h 0.1.66

// --- Version history ----------------------------------------------------
// v0.1.66: Import and Export
// v0.1.57: The other set of state icons
// v0.1.54: Initial release

namespace chrono_text {

class DocumentTabs;

// Window › Tabs: how the tabs look, their buttons, and what closes a tab.
class TabsPage : public SettingsPage
{
    Q_OBJECT

public:
    TabsPage(DocumentTabs &tabs, QSettings &settings);

    bool hasChanges() const override;
    void save() override;
    void revert() override;
    void restoreDefaults() override;
    void write(QSettings &settings) const override;
    void load(const QSettings &settings) override;

    QCheckBox *barBox() const { return m_bar; }
    QCheckBox *dimmedBox() const { return m_dimmed; }
    QCheckBox *closeButtonBox() const { return m_closeButton; }
    QCheckBox *pinButtonBox() const { return m_pinButton; }
    QCheckBox *onlyPinnedBox() const { return m_onlyPinned; }
    QCheckBox *otherButtonsBox() const { return m_otherButtons; }
    QCheckBox *doubleClickBox() const { return m_doubleClick; }
    QCheckBox *lastTabBox() const { return m_lastTab; }
    QCheckBox *otherIconsBox() const { return m_otherIcons; }

private:
    void use(const TabSettings &tabs);
    void take();  // what the controls show

    DocumentTabs &m_tabs;
    QSettings &m_settings;
    TabSettings m_saved;
    QCheckBox *m_bar;
    QCheckBox *m_dimmed;
    QCheckBox *m_closeButton;
    QCheckBox *m_pinButton;
    QCheckBox *m_onlyPinned;
    QCheckBox *m_otherButtons;
    QCheckBox *m_doubleClick;
    QCheckBox *m_lastTab;
    QCheckBox *m_otherIcons;
    bool m_isShowing = false;  // the controls are being filled
};

} // namespace chrono_text
