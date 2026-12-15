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

#include "settings_pages/recent_files_page.h"

#include "documents/recent_files.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QSpinBox>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// recent_files_page.cpp 0.1.55

// --- Version history ----------------------------------------------------
// v0.1.55: Initial release

namespace chrono_text {

RecentFilesPage::RecentFilesPage(FileCommands &files, QSettings &settings, RecentFiles &recent)
    : FilesPage(QT_TRANSLATE_NOOP("Settings", "Recent files"), {QStringLiteral("Recent Files History")}, files, settings)
    , m_recent(recent)
{
    QVBoxLayout *list = group(QT_TRANSLATE_NOOP("Settings", "The list in the File menu"));
    m_count = number(list, QT_TRANSLATE_NOOP("Settings", "Remember at most:"), QT_TRANSLATE_NOOP("Settings", "files"), 0, FileSettings::mostRecentFiles, 0);
    m_submenu = tick(list, QT_TRANSLATE_NOOP("Settings", "In a submenu"));
    m_check = tick(list, QT_TRANSLATE_NOOP("Settings", "Check at the start whether they exist"));
    QVBoxLayout *look = group(QT_TRANSLATE_NOOP("Settings", "Show"));
    m_shown = choice(look, {QT_TRANSLATE_NOOP("Settings", "Only the name"), QT_TRANSLATE_NOOP("Settings", "The full path"),
                            QT_TRANSLATE_NOOP("Settings", "At most this many characters:")}, 1);
    m_length = number(look, nullptr, nullptr, FileSettings::leastPathLength, FileSettings::mostPathLength, 1, Place::Indented);

    showInUse();
    for (QSpinBox *box : {m_count, m_length})
        connect(box, &QSpinBox::valueChanged, this, &RecentFilesPage::take);
    for (QCheckBox *box : {m_submenu, m_check})
        connect(box, &QCheckBox::toggled, this, &RecentFilesPage::take);
    connect(m_shown, &QButtonGroup::idToggled, this, [this](int, bool isOn) {
        if (isOn)
            take();
    });
}

void RecentFilesPage::show(const FileSettings &files)
{
    m_count->setValue(files.recentFiles);
    m_submenu->setChecked(files.hasRecentSubmenu);
    m_shown->button(static_cast<int>(files.recentShown))->setChecked(true);
    m_length->setValue(files.recentLength);
    m_check->setChecked(files.checksRecentFiles);
}

void RecentFilesPage::read(FileSettings &files) const
{
    files.recentFiles = m_count->value();
    files.hasRecentSubmenu = m_submenu->isChecked();
    files.recentShown = static_cast<FileSettings::RecentShown>(m_shown->checkedId());
    files.recentLength = m_length->value();
    files.checksRecentFiles = m_check->isChecked();
}

void RecentFilesPage::showUsable()
{
    setUsable(m_length, m_shown->checkedId() == static_cast<int>(FileSettings::RecentShown::Shortened));
}

void RecentFilesPage::save()
{
    FilesPage::save();
    m_recent.keepMost(m_count->value());
}

} // namespace chrono_text
