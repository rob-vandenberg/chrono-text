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

#include "settings_pages/files_page.h"
#include "chrono/dialog/c_window_blocker.h"

#include "documents/file_commands.h"
#include "view/kept_window_places.h"

#include <QCoreApplication>
#include <QFileDialog>

// --- Version ------------------------------------------------------------
// files_page.cpp 1.3.180

// --- Version history ----------------------------------------------------
// v1.3.180: This kind of window opens at the size and place where it was left
// v1.2.156: Our own modal in place of Qt's
// v0.2.92: Choosing a folder
// v0.1.66: Import and Export
// v0.1.55: Initial release

namespace chrono_text {

FilesPage::FilesPage(const char *title, const QStringList &otherNames, FileCommands &files, QSettings &settings)
    : SettingsPage(title, otherNames)
    , m_files(files)
    , m_settings(settings)
    , m_saved(files.settings())
{
}

FileSettings FilesPage::withOwnPart(FileSettings files) const
{
    read(files);
    return files;
}

bool FilesPage::hasChanges() const
{
    return withOwnPart(m_saved) != m_saved;
}

void FilesPage::save()
{
    m_saved = withOwnPart(m_saved);
    keepFileSettings(m_settings, withOwnPart(keptFileSettings(&m_settings)));  // the other pages keep theirs themselves
}

void FilesPage::revert()
{
    use(m_saved);
}

void FilesPage::write(QSettings &settings) const
{
    keepFileSettings(settings, m_files.settings());
}

void FilesPage::load(const QSettings &settings)
{
    use(keptFileSettings(&settings));
}

void FilesPage::restoreDefaults()
{
    use({});
}

void FilesPage::showInUse()
{
    use(m_files.settings());
}

void FilesPage::takeKept(const std::function<void(FileSettings &)> &change)
{
    change(m_saved);
    use(m_files.settings());
}

QString FilesPage::chooseFolder(const char *title, const QString &start)
{
    QFileDialog dialog(this, QCoreApplication::translate("Settings", title).remove(QLatin1Char(':')), start);
    dialog.setOption(QFileDialog::DontUseNativeDialog);
    dialog.setFileMode(QFileDialog::Directory);
    dialog.setOption(QFileDialog::ShowDirsOnly);
    kept_window_places::keep(&dialog, QStringLiteral("preferences-folder"));
    return CWindowBlocker::ask(&dialog) == QDialog::Accepted ? dialog.selectedFiles().value(0) : QString();
}

void FilesPage::use(const FileSettings &files)
{
    m_isShowing = true;
    show(files);
    m_isShowing = false;
    take();
}

void FilesPage::take()
{
    if (m_isShowing)
        return;
    showUsable();
    m_files.setSettings(withOwnPart(m_files.settings()));
    emit changed();
}

} // namespace chrono_text
