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

#include "settings_pages/backup_page.h"

#include "files_on_disk/shown_path.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// backup_page.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Paths are shown as Windows writes them
// v0.2.98: The fields for folders take the room in their row
// v0.2.92: The settings work
// v0.1.55: Initial release

namespace chrono_text {

BackupPage::BackupPage(FileCommands &files, QSettings &settings)
    : FilesPage(QT_TRANSLATE_NOOP("Settings", "Backup"), {QStringLiteral("Backup")}, files, settings)
{
    QVBoxLayout *old = group(QT_TRANSLATE_NOOP("Settings", "When saving, keep the old file"));
    m_kind = choice(old, {QT_TRANSLATE_NOOP("Settings", "No"), QT_TRANSLATE_NOOP("Settings", "Simple"), QT_TRANSLATE_NOOP("Settings", "With date")}, 0);
    m_hasFolder = tick(old, QT_TRANSLATE_NOOP("Settings", "In a folder of its own"));
    m_folder = wideField(old, QT_TRANSLATE_NOOP("Settings", "Folder:"), Place::Indented);
    m_browse = buttonBehind(m_folder, QT_TRANSLATE_NOOP("Settings", "Browse..."));
    showInUse();
    connect(m_kind, &QButtonGroup::idToggled, this, [this](int, bool isOn) {
        if (isOn)
            take();
    });
    connect(m_hasFolder, &QCheckBox::toggled, this, &BackupPage::take);
    connect(m_folder, &QLineEdit::textChanged, this, &BackupPage::take);
    connect(m_browse, &QPushButton::clicked, this, [this] {
        if (const QString folder = chooseFolder(QT_TRANSLATE_NOOP("Settings", "Folder:"), m_folder->text()); !folder.isEmpty())
            m_folder->setText(shownPath(folder));
    });
}

void BackupPage::show(const FileSettings &files)
{
    m_kind->button(static_cast<int>(files.oldVersion))->setChecked(true);
    m_hasFolder->setChecked(files.hasOldVersionFolder);
    m_folder->setText(shownPath(files.oldVersionFolder));
}

void BackupPage::read(FileSettings &files) const
{
    files.oldVersion = static_cast<OldVersionRules::Kind>(m_kind->checkedId());
    files.hasOldVersionFolder = m_hasFolder->isChecked();
    files.oldVersionFolder = QDir::fromNativeSeparators(m_folder->text());
}

void BackupPage::showUsable()
{
    const bool keeps = m_kind->checkedId() != static_cast<int>(OldVersionRules::Kind::None);
    setUsable(m_hasFolder, keeps);
    setUsable(m_folder, keeps && m_hasFolder->isChecked());
}

} // namespace chrono_text
