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
// tabs_page.cpp 0.2.84

// --- Version history ----------------------------------------------------
// v0.2.84: The preview at the document map
// v0.2.82: Every setting of the tabs works, except the preview at the document map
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
    QVBoxLayout *bar = group(QT_TRANSLATE_NOOP("Settings", "Tab bar"));
    m_hidden = tick(bar, QT_TRANSLATE_NOOP("Settings", "Hide"));
    m_rows = tick(bar, QT_TRANSLATE_NOOP("Settings", "Several rows"));
    m_vertical = tick(bar, QT_TRANSLATE_NOOP("Settings", "Vertical"));
    m_small = tick(bar, QT_TRANSLATE_NOOP("Settings", "Small tabs"), true);
    m_locked = tick(bar, QT_TRANSLATE_NOOP("Settings", "Lock the order"));
    m_longest = number(bar, QT_TRANSLATE_NOOP("Settings", "Longest name, 0 is no limit:"), QT_TRANSLATE_NOOP("Settings", "characters"), 0, TabSettings::longestLimit, 0);
    m_otherIcons = tick(bar, QT_TRANSLATE_NOOP("Settings", "The other set of state icons"));
    QVBoxLayout *active = group(QT_TRANSLATE_NOOP("Settings", "The active tab"));
    m_bar = tick(active, QT_TRANSLATE_NOOP("Settings", "Draw a colored bar on it"));
    m_dimmed = tick(active, QT_TRANSLATE_NOOP("Settings", "Give the other tabs another color"));
    QVBoxLayout *buttons = group(QT_TRANSLATE_NOOP("Settings", "Buttons"));
    m_closeButton = tick(buttons, QT_TRANSLATE_NOOP("Settings", "Close button"));
    m_pinButton = tick(buttons, QT_TRANSLATE_NOOP("Settings", "Pin button"));
    m_onlyPinned = tick(buttons, QT_TRANSLATE_NOOP("Settings", "Only the pin of pinned tabs"), false, Place::Indented);
    m_otherButtons = tick(buttons, QT_TRANSLATE_NOOP("Settings", "Show buttons on inactive tabs"));
    QVBoxLayout *closing = group(QT_TRANSLATE_NOOP("Settings", "Closing"));
    m_doubleClick = tick(closing, QT_TRANSLATE_NOOP("Settings", "Double click closes a tab"));
    m_lastTab = tick(closing, QT_TRANSLATE_NOOP("Settings", "Closing the last tab leaves the program"));
    QVBoxLayout *switching = group("Ctrl+Tab");
    m_list = tick(switching, QT_TRANSLATE_NOOP("Settings", "Show a list"), true);
    m_recent = tick(switching, QT_TRANSLATE_NOOP("Settings", "Most recently used first"), true);
    QVBoxLayout *preview = group(QT_TRANSLATE_NOOP("Settings", "Preview"));
    m_preview = tick(preview, QT_TRANSLATE_NOOP("Settings", "When pointing at a tab"));
    m_mapPreview = tick(preview, QT_TRANSLATE_NOOP("Settings", "At the document map"));

    use(m_saved);
    for (QCheckBox *box : {m_bar, m_dimmed, m_closeButton, m_pinButton, m_otherButtons, m_doubleClick, m_lastTab, m_otherIcons, m_hidden, m_rows, m_vertical, m_small, m_locked,
                           m_onlyPinned, m_list, m_recent, m_preview, m_mapPreview})
        connect(box, &QCheckBox::toggled, this, &TabsPage::take);
    connect(m_longest, &QSpinBox::valueChanged, this, &TabsPage::take);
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
    m_hidden->setChecked(tabs.isHidden);
    m_rows->setChecked(tabs.hasRows);
    m_vertical->setChecked(tabs.isVertical);
    m_small->setChecked(tabs.isSmall);
    m_locked->setChecked(tabs.isLocked);
    m_onlyPinned->setChecked(tabs.onlyPinnedHavePins);
    m_list->setChecked(tabs.switchesWithList);
    m_recent->setChecked(tabs.switchesToRecent);
    m_preview->setChecked(tabs.hasPreviews);
    m_mapPreview->setChecked(tabs.hasMapPreviews);
    m_longest->setValue(tabs.longestName);
    m_isShowing = false;
    take();
}

void TabsPage::take()
{
    if (m_isShowing)
        return;
    setUsable(m_otherButtons, m_closeButton->isChecked() || m_pinButton->isChecked());
    setUsable(m_onlyPinned, m_pinButton->isChecked());
    setUsable(m_rows, !m_vertical->isChecked());
    m_tabs.setSettings({.hasBar = m_bar->isChecked(), .othersAreDimmed = m_dimmed->isChecked(), .hasCloseButton = m_closeButton->isChecked(),
                        .hasPinButton = m_pinButton->isChecked(), .othersHaveButtons = m_otherButtons->isChecked(), .doubleClickCloses = m_doubleClick->isChecked(),
                        .closingTheLastLeaves = m_lastTab->isChecked(), .hasOtherIcons = m_otherIcons->isChecked(), .isHidden = m_hidden->isChecked(),
                        .hasRows = m_rows->isChecked(), .isVertical = m_vertical->isChecked(), .isSmall = m_small->isChecked(), .isLocked = m_locked->isChecked(),
                        .onlyPinnedHavePins = m_onlyPinned->isChecked(), .switchesWithList = m_list->isChecked(), .switchesToRecent = m_recent->isChecked(),
                        .hasPreviews = m_preview->isChecked(), .hasMapPreviews = m_mapPreview->isChecked(), .longestName = m_longest->value()});
    emit changed();
}

} // namespace chrono_text
