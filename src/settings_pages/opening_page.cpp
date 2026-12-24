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

#include "settings_pages/opening_page.h"

#include "documents/file_commands.h"
#include "files_on_disk/shown_path.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QCoreApplication>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// opening_page.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Paths are shown as Windows writes them
// v0.2.98: The field for the folder takes the room in its row
// v0.2.92: Dropping a folder
// v0.2.90: The extension of session files works
// v0.2.85: Follow symbolic links in Folder as Workspace
// v0.1.57: Save As starts with All types
// v0.1.55: Initial release

namespace chrono_text {

OpeningPage::OpeningPage(FileCommands &files, QSettings &settings)
    : FilesPage(QT_TRANSLATE_NOOP("Settings", "Opening and saving"), {QStringLiteral("Default Directory"), QStringLiteral("MISC.")}, files, settings)
{
    QVBoxLayout *folders = group(QT_TRANSLATE_NOOP("Settings", "Open and Save start in"));
    m_startFolder = choice(folders, {QT_TRANSLATE_NOOP("Settings", "The folder of the current file"), QT_TRANSLATE_NOOP("Settings", "The last used folder"),
                                     QT_TRANSLATE_NOOP("Settings", "This folder:")}, 0);
    m_folder = wideField(folders, nullptr, Place::Indented);
    m_browse = buttonBehind(m_folder, QT_TRANSLATE_NOOP("Settings", "Browse..."));
    QVBoxLayout *dropped = group(QT_TRANSLATE_NOOP("Settings", "Dropping a folder"));
    m_dropped = tick(dropped, QT_TRANSLATE_NOOP("Settings", "Opens its files"));
    QVBoxLayout *changes = group(QT_TRANSLATE_NOOP("Settings", "Changed by another program"));
    m_watch = choice(changes, {QT_TRANSLATE_NOOP("Settings", "Watch the current file"), QT_TRANSLATE_NOOP("Settings", "Watch all open files"),
                               QT_TRANSLATE_NOOP("Settings", "Don't watch")}, 0);
    m_reload = tick(changes, QT_TRANSLATE_NOOP("Settings", "Reload without asking"));
    m_lastLine = tick(changes, QT_TRANSLATE_NOOP("Settings", "Go to the last line after it"));
    QVBoxLayout *opening = group(QT_TRANSLATE_NOOP("Settings", "Encoding"));
    m_detect = tick(opening, QT_TRANSLATE_NOOP("Settings", "Detect the encoding"));
    QVBoxLayout *types = group(QT_TRANSLATE_NOOP("Settings", "Save As"));
    m_allTypes = tick(types, QT_TRANSLATE_NOOP("Settings", "Save As starts with All types"));
    QVBoxLayout *saving = group(QT_TRANSLATE_NOOP("Settings", "Save All"));
    m_saveAll = tick(saving, QT_TRANSLATE_NOOP("Settings", "Ask before Save All"));
    QVBoxLayout *sessions = group(QT_TRANSLATE_NOOP("Settings", "Sessions and workspaces"));
    constexpr int extensionWidth = 80;
    m_session = field(sessions, QT_TRANSLATE_NOOP("Settings", "Extension of session files:"), Place::Normal, extensionWidth);
    setUsable(field(sessions, QT_TRANSLATE_NOOP("Settings", "Extension of workspace files:"), Place::Normal, extensionWidth), false);  // comes later
    m_links = tick(sessions, QT_TRANSLATE_NOOP("Settings", "Follow symbolic links in Folder as Workspace"));
    showInUse();
    for (QButtonGroup *choice : {m_startFolder, m_watch}) {
        connect(choice, &QButtonGroup::idToggled, this, [this](int, bool isOn) {
            if (isOn)
                take();
        });
    }
    for (QLineEdit *each : {m_folder, m_session})
        connect(each, &QLineEdit::textChanged, this, &OpeningPage::take);
    connect(m_browse, &QPushButton::clicked, this, &OpeningPage::browse);
    for (QCheckBox *box : {m_dropped, m_reload, m_lastLine, m_detect, m_saveAll, m_allTypes, m_links})
        connect(box, &QCheckBox::toggled, this, &OpeningPage::take);
    connect(&this->files(), &FileCommands::saveAllNeverAsks, this, &OpeningPage::takeKeptSaveAll);
    connect(&this->files(), &FileCommands::appendExtensionKept, this,
            [this](bool appends) { takeKept([appends](FileSettings &saved) { saved.appendsExtension = appends; }); });
}

void OpeningPage::show(const FileSettings &files)
{
    m_startFolder->button(static_cast<int>(files.startFolder))->setChecked(true);
    m_folder->setText(shownPath(files.folder));
    m_watch->button(static_cast<int>(files.watch))->setChecked(true);
    m_reload->setChecked(files.reloadsWithoutAsking);
    m_lastLine->setChecked(files.goesToLastLine);
    m_detect->setChecked(files.detectsCharacterSet);
    m_saveAll->setChecked(files.asksBeforeSaveAll);
    m_allTypes->setChecked(!files.appendsExtension);
    m_links->setChecked(files.followsWorkspaceLinks);
    m_dropped->setChecked(files.opensDroppedFolders);
    m_session->setText(files.sessionExtension);
}

void OpeningPage::read(FileSettings &files) const
{
    files.startFolder = static_cast<FileSettings::StartFolder>(m_startFolder->checkedId());
    files.folder = QDir::fromNativeSeparators(m_folder->text());
    files.watch = static_cast<FileSettings::Watch>(m_watch->checkedId());
    files.reloadsWithoutAsking = m_reload->isChecked();
    files.goesToLastLine = m_lastLine->isChecked();
    files.detectsCharacterSet = m_detect->isChecked();
    files.asksBeforeSaveAll = m_saveAll->isChecked();
    files.appendsExtension = !m_allTypes->isChecked();
    files.followsWorkspaceLinks = m_links->isChecked();
    files.opensDroppedFolders = m_dropped->isChecked();
    files.sessionExtension = m_session->text();
}

void OpeningPage::showUsable()
{
    const bool isThis = m_startFolder->checkedId() == static_cast<int>(FileSettings::StartFolder::This);
    const bool isWatched = m_watch->checkedId() != static_cast<int>(FileSettings::Watch::None);
    setUsable(m_folder, isThis);
    setUsable(m_reload, isWatched);
    setUsable(m_lastLine, isWatched);
}

void OpeningPage::browse()
{
    if (const QString folder = chooseFolder(QT_TRANSLATE_NOOP("Settings", "This folder:"), m_folder->text()); !folder.isEmpty())
        m_folder->setText(shownPath(folder));
}

void OpeningPage::takeKeptSaveAll()
{
    takeKept([](FileSettings &saved) { saved.asksBeforeSaveAll = false; });
}

} // namespace chrono_text
