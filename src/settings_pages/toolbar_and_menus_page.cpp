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

#include "settings_pages/toolbar_and_menus_page.h"

#include "documents/document_status_bar.h"
#include "documents/status_bar_menu.h"
#include "main_window.h"

#include <QCheckBox>
#include <QComboBox>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// toolbar_and_menus_page.cpp 0.1.66

// --- Version history ----------------------------------------------------
// v0.1.66: Import and Export
// v0.1.57: The grey settings that were missing
// v0.1.54: Initial release

namespace chrono_text {

ToolbarAndMenusPage::ToolbarAndMenusPage(MainWindow &window)
    : SettingsPage(QT_TRANSLATE_NOOP("Settings", "Toolbar and menus"), {QStringLiteral("General"), QStringLiteral("Toolbar"), QStringLiteral("MISC.")})
    , m_window(window)
    , m_statusBar(*window.documentStatusBar())
    , m_saved(inUse())
{
    QVBoxLayout *toolbar = group(QT_TRANSLATE_NOOP("Settings", "Toolbar"));
    tick(toolbar, QT_TRANSLATE_NOOP("Settings", "Show the toolbar"), true);
    shortChoice(toolbar, QT_TRANSLATE_NOOP("Settings", "Icons:"), {QT_TRANSLATE_NOOP("Settings", "Small"), QT_TRANSLATE_NOOP("Settings", "Large")}, 0,
                Place::Indented);
    shortChoice(toolbar, QT_TRANSLATE_NOOP("Settings", "Icon style:"),
                {QT_TRANSLATE_NOOP("Settings", "Fluent"), QT_TRANSLATE_NOOP("Settings", "Filled"), QT_TRANSLATE_NOOP("Settings", "Standard")}, 2, Place::Indented);
    shortChoice(toolbar, QT_TRANSLATE_NOOP("Settings", "Color:"),
                {QT_TRANSLATE_NOOP("Settings", "The whole icon"), QT_TRANSLATE_NOOP("Settings", "A part of it")}, 1, Place::Indented);
    QComboBox *color = list(toolbar, QT_TRANSLATE_NOOP("Settings", "Which color:"),
                            {QT_TRANSLATE_NOOP("Settings", "Default"), QT_TRANSLATE_NOOP("Settings", "Red"), QT_TRANSLATE_NOOP("Settings", "Green"),
                             QT_TRANSLATE_NOOP("Settings", "Blue"), QT_TRANSLATE_NOOP("Settings", "Purple"), QT_TRANSLATE_NOOP("Settings", "Cyan"),
                             QT_TRANSLATE_NOOP("Settings", "Olive"), QT_TRANSLATE_NOOP("Settings", "Yellow"),
                             QT_TRANSLATE_NOOP("Settings", "The desktop's accent color"), QT_TRANSLATE_NOOP("Settings", "Own color")}, 0, nullptr, Place::Indented);
    buttonBehind(color, QT_TRANSLATE_NOOP("Settings", "Color..."));
    QVBoxLayout *menuBar = group(QT_TRANSLATE_NOOP("Settings", "Menu bar"));
    tick(menuBar, QT_TRANSLATE_NOOP("Settings", "Show the menu bar"), true);
    tick(menuBar, QT_TRANSLATE_NOOP("Settings", "Show the buttons for a new tab, the list of tabs and closing the tab"), true);
    QVBoxLayout *statusBar = group(QT_TRANSLATE_NOOP("Settings", "Status bar"));
    m_statusBarBox = tick(statusBar, QT_TRANSLATE_NOOP("Settings", "Show the status bar"));
    for (const auto &[section, text] : StatusBarMenu::sections())
        m_parts.push_back(tick(statusBar, text, true, Place::Indented, "StatusBar"));
    QVBoxLayout *title = group(QT_TRANSLATE_NOOP("Settings", "Title bar"));
    m_title = tick(title, QT_TRANSLATE_NOOP("Settings", "Only the file name"));
    QVBoxLayout *panels = group(QT_TRANSLATE_NOOP("Settings", "Side panels that open again at the next start"));
    for (const char *panel : {QT_TRANSLATE_NOOP("Settings", "Project Panels"), QT_TRANSLATE_NOOP("Settings", "Folder as Workspace"),
                              QT_TRANSLATE_NOOP("Settings", "Document Map"), QT_TRANSLATE_NOOP("Settings", "Document List"),
                              QT_TRANSLATE_NOOP("Settings", "Function List"), QT_TRANSLATE_NOOP("Settings", "Character Panel"),
                              QT_TRANSLATE_NOOP("Settings", "Clipboard History"), QT_TRANSLATE_NOOP("Settings", "Panels of plugins")})
        tick(panels, panel);
    QVBoxLayout *tray = group(QT_TRANSLATE_NOOP("Settings", "System tray"));
    choice(tray, {QT_TRANSLATE_NOOP("Settings", "Nothing"), QT_TRANSLATE_NOOP("Settings", "Minimize to it"), QT_TRANSLATE_NOOP("Settings", "Close to it"),
                  QT_TRANSLATE_NOOP("Settings", "Both")}, 0);
    QVBoxLayout *sounds = group(QT_TRANSLATE_NOOP("Settings", "Sounds"));
    tick(sounds, QT_TRANSLATE_NOOP("Settings", "Mute all sounds"));
    for (QVBoxLayout *each : {toolbar, menuBar, panels, tray, sounds})
        comesLater(each);

    use(m_saved);
    connect(m_statusBarBox, &QCheckBox::toggled, this, &ToolbarAndMenusPage::take);
    connect(m_title, &QCheckBox::toggled, this, &ToolbarAndMenusPage::take);
    for (QCheckBox *box : m_parts)
        connect(box, &QCheckBox::toggled, this, &ToolbarAndMenusPage::take);
    // What the user ticks in the right click menu is kept at once: the box here follows, and it is no change of this page.
    connect(m_statusBar.boxes(), &StatusBarMenu::chosen, this, [this](StatusBarSections::Section section) {
        const Values now = inUse();
        for (std::size_t index = 0; index < m_parts.size(); ++index) {
            if (StatusBarMenu::sections()[index].first == section)
                m_saved.parts[index] = now.parts[index];
        }
        use(now);
    });
}

ToolbarAndMenusPage::Values ToolbarAndMenusPage::inUse() const
{
    Values values;
    values.hasStatusBar = m_statusBar.isShown();
    for (const auto &[section, text] : StatusBarMenu::sections())
        values.parts.push_back(m_statusBar.boxes()->isShown(section));
    values.hasShortTitle = m_window.hasShortTitle();
    return values;
}

bool ToolbarAndMenusPage::hasChanges() const
{
    return inUse() != m_saved;
}

void ToolbarAndMenusPage::save()
{
    m_saved = inUse();
    m_statusBar.keepShown();
    for (const auto &[section, text] : StatusBarMenu::sections())
        m_statusBar.boxes()->keep(section);
    m_window.keepTitle();
}

void ToolbarAndMenusPage::revert()
{
    use(m_saved);
}

void ToolbarAndMenusPage::write(QSettings &settings) const
{
    m_statusBar.writeShown(settings);
    for (const auto &[section, text] : StatusBarMenu::sections())
        m_statusBar.boxes()->write(settings, section);
    m_window.writeTitle(settings);
}

void ToolbarAndMenusPage::load(const QSettings &settings)
{
    Values values;
    values.hasStatusBar = DocumentStatusBar::isKeptShown(settings);
    for (const auto &[section, text] : StatusBarMenu::sections())
        values.parts.push_back(StatusBarMenu::isKeptShown(settings, section));
    values.hasShortTitle = MainWindow::hasKeptShortTitle(settings);
    use(values);
}

void ToolbarAndMenusPage::restoreDefaults()
{
    Values defaults;
    defaults.parts.assign(m_parts.size(), true);
    use(defaults);
}

void ToolbarAndMenusPage::use(const Values &values)
{
    m_isShowing = true;
    m_statusBarBox->setChecked(values.hasStatusBar);
    for (std::size_t index = 0; index < m_parts.size(); ++index)
        m_parts[index]->setChecked(values.parts[index]);
    m_title->setChecked(values.hasShortTitle);
    m_isShowing = false;
    take();
}

void ToolbarAndMenusPage::take()
{
    if (m_isShowing)
        return;
    m_statusBar.setShown(m_statusBarBox->isChecked());
    for (std::size_t index = 0; index < m_parts.size(); ++index) {
        setUsable(m_parts[index], m_statusBarBox->isChecked());
        m_statusBar.boxes()->show(StatusBarMenu::sections()[index].first, m_parts[index]->isChecked());
    }
    m_window.setHasShortTitle(m_title->isChecked());
    emit changed();
}

} // namespace chrono_text
