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

#include "settings_pages/tabs_page.h"

#include "documents/document_tabs.h"

#include <QCheckBox>
#include <QSpinBox>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// tabs_page.cpp 0.1.67

// --- Version history ----------------------------------------------------
// v0.1.67: The name of "Show buttons on inactive tabs"
// v0.1.66: Import and Export
// v0.1.57: The other set of state icons
// v0.1.54: Initial release

namespace chrono_text {

TabsPage::TabsPage(DocumentTabs &tabs, QSettings &settings)
    : SettingsPage(QT_TRANSLATE_NOOP("Settings", "Tabs"), {QStringLiteral("Tab Bar"), QStringLiteral("MISC.")})
    , m_tabs(tabs)
    , m_settings(settings)
    , m_saved(tabs.settings())
{
    constexpr int longestName = 1000;
    QVBoxLayout *bar = group(QT_TRANSLATE_NOOP("Settings", "Tab bar"));
    std::vector<QWidget *> later;  // a part of a group that works
    later.push_back(tick(bar, QT_TRANSLATE_NOOP("Settings", "Hide")));
    later.push_back(tick(bar, QT_TRANSLATE_NOOP("Settings", "Several rows")));
    later.push_back(tick(bar, QT_TRANSLATE_NOOP("Settings", "Vertical")));
    later.push_back(tick(bar, QT_TRANSLATE_NOOP("Settings", "Small tabs"), true));
    later.push_back(tick(bar, QT_TRANSLATE_NOOP("Settings", "Lock the order")));
    later.push_back(number(bar, QT_TRANSLATE_NOOP("Settings", "Longest name, 0 is no limit:"), QT_TRANSLATE_NOOP("Settings", "characters"), 0, longestName, 0));
    for (QWidget *each : later)
        setUsable(each, false);
    m_otherIcons = tick(bar, QT_TRANSLATE_NOOP("Settings", "The other set of state icons"));
    QVBoxLayout *active = group(QT_TRANSLATE_NOOP("Settings", "The active tab"));
    m_bar = tick(active, QT_TRANSLATE_NOOP("Settings", "Draw a colored bar on it"));
    m_dimmed = tick(active, QT_TRANSLATE_NOOP("Settings", "Give the other tabs another color"));
    QVBoxLayout *buttons = group(QT_TRANSLATE_NOOP("Settings", "Buttons"));
    m_closeButton = tick(buttons, QT_TRANSLATE_NOOP("Settings", "Close button"));
    m_pinButton = tick(buttons, QT_TRANSLATE_NOOP("Settings", "Pin button"));
    m_onlyPinned = tick(buttons, QT_TRANSLATE_NOOP("Settings", "Only the pin of pinned tabs"), false, Place::Indented);
    setUsable(m_onlyPinned, false);  // until the tabs have a menu that can pin
    m_otherButtons = tick(buttons, QT_TRANSLATE_NOOP("Settings", "Show buttons on inactive tabs"));
    QVBoxLayout *closing = group(QT_TRANSLATE_NOOP("Settings", "Closing"));
    m_doubleClick = tick(closing, QT_TRANSLATE_NOOP("Settings", "Double click closes a tab"));
    m_lastTab = tick(closing, QT_TRANSLATE_NOOP("Settings", "Closing the last tab leaves the program"));
    QVBoxLayout *switching = group("Ctrl+Tab");
    tick(switching, QT_TRANSLATE_NOOP("Settings", "Show a list"), true);
    tick(switching, QT_TRANSLATE_NOOP("Settings", "Most recently used first"), true);
    QVBoxLayout *preview = group(QT_TRANSLATE_NOOP("Settings", "Preview"));
    tick(preview, QT_TRANSLATE_NOOP("Settings", "When pointing at a tab"));
    tick(preview, QT_TRANSLATE_NOOP("Settings", "At the document map"));
    for (QVBoxLayout *each : {switching, preview})
        comesLater(each);

    use(m_saved);
    for (QCheckBox *box : {m_bar, m_dimmed, m_closeButton, m_pinButton, m_otherButtons, m_doubleClick, m_lastTab, m_otherIcons})
        connect(box, &QCheckBox::toggled, this, &TabsPage::take);
}

bool TabsPage::hasChanges() const
{
    return m_tabs.settings() != m_saved;
}

void TabsPage::save()
{
    m_saved = m_tabs.settings();
    keepTabSettings(m_settings, m_saved);
}

void TabsPage::revert()
{
    use(m_saved);
}

void TabsPage::write(QSettings &settings) const
{
    keepTabSettings(settings, m_tabs.settings());
}

void TabsPage::load(const QSettings &settings)
{
    use(keptTabSettings(&settings));
}

void TabsPage::restoreDefaults()
{
    use({});
}

void TabsPage::use(const TabSettings &tabs)
{
    m_isShowing = true;
    m_bar->setChecked(tabs.hasBar);
    m_dimmed->setChecked(tabs.othersAreDimmed);
    m_closeButton->setChecked(tabs.hasCloseButton);
    m_pinButton->setChecked(tabs.hasPinButton);
    m_otherButtons->setChecked(tabs.othersHaveButtons);
    m_doubleClick->setChecked(tabs.doubleClickCloses);
    m_lastTab->setChecked(tabs.closingTheLastLeaves);
    m_otherIcons->setChecked(tabs.hasOtherIcons);
    m_isShowing = false;
    take();
}

void TabsPage::take()
{
    if (m_isShowing)
        return;
    setUsable(m_otherButtons, m_closeButton->isChecked() || m_pinButton->isChecked());
    m_tabs.setSettings({m_bar->isChecked(), m_dimmed->isChecked(), m_closeButton->isChecked(), m_pinButton->isChecked(), m_otherButtons->isChecked(),
                        m_doubleClick->isChecked(), m_lastTab->isChecked(), m_otherIcons->isChecked()});
    emit changed();
}

} // namespace chrono_text
