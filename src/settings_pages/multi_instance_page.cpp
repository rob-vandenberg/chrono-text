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


#include "settings_pages/multi_instance_page.h"

#include "main_window.h"

#include <QAbstractButton>
#include <QButtonGroup>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// multi_instance_page.cpp 0.3.128

// --- Version history ----------------------------------------------------
// v0.3.128: Initial release

namespace chrono_text {

MultiInstancePage::MultiInstancePage(FileCommands &files, QSettings &settings, MainWindow &window)
    : FilesPage(QT_TRANSLATE_NOOP("Settings", "Multi-instance"), {QStringLiteral("MISC.")}, files, settings)
    , m_window(window)
    , m_savedTray(window.systemTray()->use())
{
    QVBoxLayout *instances = group(QT_TRANSLATE_NOOP("Settings", "More than one instance"));
    m_instances = choice(instances, {QT_TRANSLATE_NOOP("Settings", "One instance"), QT_TRANSLATE_NOOP("Settings", "Always a new instance"),
                                     QT_TRANSLATE_NOOP("Settings", "Open a session in a new instance (and save the session automatically on exit)")}, 0);
    QVBoxLayout *tray = group(QT_TRANSLATE_NOOP("Settings", "System tray"));
    m_tray = choice(tray, {QT_TRANSLATE_NOOP("Settings", "Nothing"), QT_TRANSLATE_NOOP("Settings", "Minimize to the tray"), QT_TRANSLATE_NOOP("Settings", "Close to the tray"),
                           QT_TRANSLATE_NOOP("Settings", "Both")}, 0);
    // A desktop without a system tray: the choice could never work, so it isn't shown.
    if (!SystemTray::isAvailable())
        hideGroup(groupCount() - 1);

    showInUse();
    showTray(m_savedTray);
    connect(m_instances, &QButtonGroup::idToggled, this, [this](int, bool isOn) {
        if (isOn)
            take();
    });
    connect(m_tray, &QButtonGroup::idToggled, this, [this](int, bool isOn) {
        if (isOn)
            takeTray();
    });
}

bool MultiInstancePage::hasChanges() const
{
    return FilesPage::hasChanges() || m_window.systemTray()->use() != m_savedTray;
}

void MultiInstancePage::save()
{
    FilesPage::save();
    m_savedTray = m_window.systemTray()->use();
    m_window.systemTray()->keepUse();
}

void MultiInstancePage::revert()
{
    FilesPage::revert();
    showTray(m_savedTray);
}

void MultiInstancePage::restoreDefaults()
{
    FilesPage::restoreDefaults();
    showTray(TrayUse::Nothing);
}

void MultiInstancePage::write(QSettings &settings) const
{
    FilesPage::write(settings);
    SystemTray::writeUse(settings, m_window.systemTray()->use());
}

void MultiInstancePage::load(const QSettings &settings)
{
    FilesPage::load(settings);
    showTray(SystemTray::keptUse(settings));
}

void MultiInstancePage::show(const FileSettings &files)
{
    m_instances->button(static_cast<int>(files.instances))->setChecked(true);
}

void MultiInstancePage::read(FileSettings &files) const
{
    files.instances = static_cast<FileSettings::Instances>(m_instances->checkedId());
}

void MultiInstancePage::showTray(TrayUse use)
{
    m_isShowingTray = true;
    m_tray->button(static_cast<int>(use))->setChecked(true);
    m_isShowingTray = false;
    takeTray();
}

void MultiInstancePage::takeTray()
{
    if (m_isShowingTray)
        return;
    m_window.systemTray()->setUse(static_cast<TrayUse>(m_tray->checkedId()));
    emit changed();
}

} // namespace chrono_text
