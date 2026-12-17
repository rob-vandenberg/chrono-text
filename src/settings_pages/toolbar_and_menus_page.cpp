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
#include "settings/scaled_sizes.h"

#include "documents/document_status_bar.h"
#include "documents/status_bar_menu.h"
#include "language_switch.h"
#include "main_window.h"
#include "panels/dock_panel.h"
#include "sounds.h"
#include "settings_pages/color_choice.h"
#include "toolbar/toolbar.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// toolbar_and_menus_page.cpp 0.2.125

// --- Version history ----------------------------------------------------
// v0.2.125: The system tray and the sounds work
// v0.2.98: The list of colors gets narrower before the page is too wide
// v0.2.88: The menu bar, and panels that open again
// v0.2.87: The toolbar works
// v0.1.66: Import and Export
// v0.1.57: The grey settings that were missing
// v0.1.54: Initial release

namespace chrono_text {

ToolbarAndMenusPage::ToolbarAndMenusPage(MainWindow &window)
    : SettingsPage(QT_TRANSLATE_NOOP("Settings", "Toolbar and menus"), {QStringLiteral("General"), QStringLiteral("Toolbar"), QStringLiteral("MISC.")})
    , m_window(window)
    , m_statusBar(*window.documentStatusBar())
    , m_toolbar(*window.toolbar())
    , m_saved(inUse())
{
    QVBoxLayout *toolbar = group(QT_TRANSLATE_NOOP("Settings", "Toolbar"));
    addToolbarGroup(toolbar);
    QVBoxLayout *menuBar = group(QT_TRANSLATE_NOOP("Settings", "Menu bar"));
    m_menuBarBox = tick(menuBar, QT_TRANSLATE_NOOP("Settings", "Show the menu bar"), true);
    m_tabButtonsBox = tick(menuBar, QT_TRANSLATE_NOOP("Settings", "Show the buttons for a new tab, the list of tabs and closing the tab"), true);
    QVBoxLayout *statusBar = group(QT_TRANSLATE_NOOP("Settings", "Status bar"));
    m_statusBarBox = tick(statusBar, QT_TRANSLATE_NOOP("Settings", "Show the status bar"));
    for (const auto &[section, text] : StatusBarMenu::sections())
        m_parts.push_back(tick(statusBar, text, true, Place::Indented, "StatusBar"));
    QVBoxLayout *title = group(QT_TRANSLATE_NOOP("Settings", "Title bar"));
    m_title = tick(title, QT_TRANSLATE_NOOP("Settings", "Only the file name"));
    QVBoxLayout *panels = group(QT_TRANSLATE_NOOP("Settings", "Side panels that open again at the next start"));
    addPanelsGroup(panels);
    QVBoxLayout *tray = group(QT_TRANSLATE_NOOP("Settings", "System tray"));
    m_tray = choice(tray, {QT_TRANSLATE_NOOP("Settings", "Nothing"), QT_TRANSLATE_NOOP("Settings", "Minimize to the tray"), QT_TRANSLATE_NOOP("Settings", "Close to the tray"),
                           QT_TRANSLATE_NOOP("Settings", "Both")}, 0);
    // A desktop without a system tray: the choice could never work, so it isn't shown.
    if (!SystemTray::isAvailable())
        hideGroup(groupCount() - 1);
    QVBoxLayout *sounds = group(QT_TRANSLATE_NOOP("Settings", "Sounds"));
    m_muteBox = tick(sounds, QT_TRANSLATE_NOOP("Settings", "Mute all sounds"));

    use(m_saved);
    connect(m_statusBarBox, &QCheckBox::toggled, this, &ToolbarAndMenusPage::take);
    connect(m_tray, &QButtonGroup::idToggled, this, &ToolbarAndMenusPage::take);
    for (QCheckBox *box : {m_title, m_menuBarBox, m_tabButtonsBox, m_muteBox})
        connect(box, &QCheckBox::toggled, this, &ToolbarAndMenusPage::take);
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

void ToolbarAndMenusPage::addToolbarGroup(QVBoxLayout *group)
{
    m_toolbarBox = tick(group, QT_TRANSLATE_NOOP("Settings", "Show the toolbar"));
    m_iconSizes = shortChoice(group, QT_TRANSLATE_NOOP("Settings", "Icons:"), {QT_TRANSLATE_NOOP("Settings", "Small"), QT_TRANSLATE_NOOP("Settings", "Large")}, 0, Place::Indented);
    m_iconStyles = shortChoice(group, QT_TRANSLATE_NOOP("Settings", "Style:"),
                               {QT_TRANSLATE_NOOP("Settings", "Fluent"), QT_TRANSLATE_NOOP("Settings", "Filled"), QT_TRANSLATE_NOOP("Settings", "Standard")}, 2, Place::Indented);
    m_colorings = shortChoice(group, QT_TRANSLATE_NOOP("Settings", "Coloring:"), {QT_TRANSLATE_NOOP("Settings", "Complete"), QT_TRANSLATE_NOOP("Settings", "Partial")}, 0, Place::Indented);
    // In the order of IconColor.
    m_color = list(group, QT_TRANSLATE_NOOP("Settings", "Color:"),
                   {QT_TRANSLATE_NOOP("Settings", "Default"), QT_TRANSLATE_NOOP("Settings", "Red"), QT_TRANSLATE_NOOP("Settings", "Green"), QT_TRANSLATE_NOOP("Settings", "Blue"),
                    QT_TRANSLATE_NOOP("Settings", "Purple"), QT_TRANSLATE_NOOP("Settings", "Cyan"), QT_TRANSLATE_NOOP("Settings", "Olive"), QT_TRANSLATE_NOOP("Settings", "Yellow"),
                    QT_TRANSLATE_NOOP("Settings", "The desktop's accent color"), QT_TRANSLATE_NOOP("Settings", "Own color")}, 0, nullptr, Place::Indented);
    constexpr int leastListWidth = 120;  // before the page is too wide
    setScaledMinimumWidth(m_color, leastListWidth);
    m_ownColor = new ColorChoice;
    showTranslated(m_ownColor, [this] { m_ownColor->setName(QCoreApplication::translate("Settings", "Own color")); });
    auto *row = static_cast<QBoxLayout *>(m_color->parentWidget()->layout());
    row->insertWidget(row->indexOf(m_color) + 1, m_ownColor);
    connect(m_toolbarBox, &QCheckBox::toggled, this, &ToolbarAndMenusPage::take);
    for (QButtonGroup *choice : {m_iconSizes, m_iconStyles, m_colorings})
        connect(choice, &QButtonGroup::idToggled, this, &ToolbarAndMenusPage::take);
    connect(m_color, &QComboBox::currentIndexChanged, this, &ToolbarAndMenusPage::take);
    connect(m_ownColor, &ColorChoice::changed, this, &ToolbarAndMenusPage::take);
    // "Show the toolbar" in the menu of the toolbar is kept at once: the box here follows, and it is no change of this page.
    connect(&m_toolbar, &Toolbar::shownChosen, this, [this] {
        const Values now = inUse();
        m_saved.toolbar.isShown = now.toolbar.isShown;
        use(now);
    });
}

void ToolbarAndMenusPage::addPanelsGroup(QVBoxLayout *group)
{
    const auto add = [this, group](const char *text) {
        m_panels.push_back(tick(group, text));
        connect(m_panels.back(), &QCheckBox::toggled, this, &ToolbarAndMenusPage::take);
    };
    // Those that aren't built yet stand between them, grey.
    const auto addLater = [this, group](const char *text) { setUsable(tick(group, text), false); };
    for (const char *text : {QT_TRANSLATE_NOOP("Settings", "Clipboard History"), QT_TRANSLATE_NOOP("Settings", "Document List"), QT_TRANSLATE_NOOP("Settings", "Character Panel"),
                             QT_TRANSLATE_NOOP("Settings", "Folder as Workspace")})
        add(text);
    addLater(QT_TRANSLATE_NOOP("Settings", "Project Panels"));
    add(QT_TRANSLATE_NOOP("Settings", "Document Map"));
    add(QT_TRANSLATE_NOOP("Settings", "Function List"));
    addLater(QT_TRANSLATE_NOOP("Settings", "Panels of plugins"));
}

void ToolbarAndMenusPage::takeToolbar()
{
    ToolbarLook look = m_toolbar.look();
    look.isShown = m_toolbarBox->isChecked();
    look.isLarge = m_iconSizes->checkedId() == 1;
    look.style = static_cast<IconStyle>(m_iconStyles->checkedId());
    look.isPartial = m_colorings->checkedId() == 1;
    look.color = static_cast<IconColor>(m_color->currentIndex());
    look.ownColor = m_ownColor->color().value_or(look.ownColor);
    m_toolbar.setLook(look);
    // The drawings of Standard have colors of their own.
    const bool takesColor = look.isShown && look.style != IconStyle::Standard;
    setUsable(m_iconSizes, look.isShown);
    setUsable(m_iconStyles, look.isShown);
    setUsable(m_colorings, takesColor);
    setUsable(m_color, takesColor);
    m_ownColor->setEnabled(look.color == IconColor::Own);
}

ToolbarAndMenusPage::Values ToolbarAndMenusPage::inUse() const
{
    Values values;
    values.hasStatusBar = m_statusBar.isShown();
    for (const auto &[section, text] : StatusBarMenu::sections())
        values.parts.push_back(m_statusBar.boxes()->isShown(section));
    values.hasShortTitle = m_window.hasShortTitle();
    values.toolbar = m_toolbar.look();
    values.menuBar = m_window.menuBarView()->look();
    for (const DockPanel *panel : m_window.reopeningPanels())
        values.panels.push_back(panel->reopens());
    values.tray = m_window.systemTray()->use();
    values.isMuted = sounds::isMuted();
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
    m_toolbar.keepLook();
    m_window.menuBarView()->keepLook();
    for (DockPanel *panel : m_window.reopeningPanels())
        panel->keepReopens();
    m_window.systemTray()->keepUse();
    m_window.keepMuted();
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
    writeToolbarLook(settings, m_toolbar.look());
    MenuBarView::write(settings, m_window.menuBarView()->look());
    for (const DockPanel *panel : m_window.reopeningPanels())
        panel->writeReopens(settings, panel->reopens());
    SystemTray::writeUse(settings, m_window.systemTray()->use());
    sounds::writeMuted(settings, sounds::isMuted());
}

void ToolbarAndMenusPage::load(const QSettings &settings)
{
    Values values;
    values.hasStatusBar = DocumentStatusBar::isKeptShown(settings);
    for (const auto &[section, text] : StatusBarMenu::sections())
        values.parts.push_back(StatusBarMenu::isKeptShown(settings, section));
    values.hasShortTitle = MainWindow::hasKeptShortTitle(settings);
    values.toolbar = keptToolbarLook(settings);
    values.menuBar = MenuBarView::kept(settings);
    for (const DockPanel *panel : m_window.reopeningPanels())
        values.panels.push_back(panel->isKeptReopening(settings));
    values.tray = SystemTray::keptUse(settings);
    values.isMuted = sounds::isKeptMuted(settings);
    use(values);
}

void ToolbarAndMenusPage::restoreDefaults()
{
    Values defaults;
    defaults.parts.assign(m_parts.size(), true);
    defaults.panels.assign(m_panels.size(), false);
    use(defaults);
}

void ToolbarAndMenusPage::use(const Values &values)
{
    m_isShowing = true;
    m_statusBarBox->setChecked(values.hasStatusBar);
    for (std::size_t index = 0; index < m_parts.size(); ++index)
        m_parts[index]->setChecked(values.parts[index]);
    m_title->setChecked(values.hasShortTitle);
    m_menuBarBox->setChecked(values.menuBar.isShown);
    m_tabButtonsBox->setChecked(values.menuBar.hasButtons);
    for (std::size_t index = 0; index < m_panels.size(); ++index)
        m_panels[index]->setChecked(values.panels[index]);
    m_toolbarBox->setChecked(values.toolbar.isShown);
    m_iconSizes->button(values.toolbar.isLarge ? 1 : 0)->setChecked(true);
    m_iconStyles->button(static_cast<int>(values.toolbar.style))->setChecked(true);
    m_colorings->button(values.toolbar.isPartial ? 1 : 0)->setChecked(true);
    m_color->setCurrentIndex(static_cast<int>(values.toolbar.color));
    m_ownColor->show(values.toolbar.ownColor, true, false);
    m_tray->button(static_cast<int>(values.tray))->setChecked(true);
    m_muteBox->setChecked(values.isMuted);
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
    takeToolbar();
    m_window.menuBarView()->setLook({.isShown = m_menuBarBox->isChecked(), .hasButtons = m_tabButtonsBox->isChecked()});
    const std::vector<DockPanel *> panels = m_window.reopeningPanels();
    for (std::size_t index = 0; index < m_panels.size(); ++index)
        panels[index]->setReopens(m_panels[index]->isChecked());
    m_window.systemTray()->setUse(static_cast<TrayUse>(m_tray->checkedId()));
    sounds::setMuted(m_muteBox->isChecked());
    emit changed();
}

} // namespace chrono_text
