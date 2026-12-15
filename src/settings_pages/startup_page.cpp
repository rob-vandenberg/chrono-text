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

#include "settings_pages/startup_page.h"

#include "documents/questions.h"

#include <QDesktopServices>
#include <QDir>
#include <QLineEdit>
#include <QPushButton>
#include <QUrl>
#include <QCheckBox>
#include <QSpinBox>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// startup_page.cpp 0.1.57

// --- Version history ----------------------------------------------------
// v0.1.57: The folder of the copies; the grey settings folder
// v0.1.55: Initial release

namespace chrono_text {

StartupPage::StartupPage(FileCommands &files, QSettings &settings, const QString &copiesFolder)
    : FilesPage(QT_TRANSLATE_NOOP("Settings", "Startup"), {QStringLiteral("Backup"), QStringLiteral("New Document")}, files, settings)
{
    QVBoxLayout *start = group(QT_TRANSLATE_NOOP("Settings", "When the program starts"));
    m_reopen = tick(start, QT_TRANSLATE_NOOP("Settings", "Reopen the files of last time"));
    m_restore = tick(start, QT_TRANSLATE_NOOP("Settings", "Restore unsaved changes too"), false, Place::Indented);
    m_unreachable = tick(start, QT_TRANSLATE_NOOP("Settings", "Also show files that can't be reached"), false, Place::Indented);
    m_newFile = tick(start, QT_TRANSLATE_NOOP("Settings", "Always open a new file too"));
    QVBoxLayout *copies = group(QT_TRANSLATE_NOOP("Settings", "Unsaved changes"));
    m_seconds = number(copies, QT_TRANSLATE_NOOP("Settings", "Keep a copy every:"),
                       QT_TRANSLATE_NOOP("Settings", "seconds"), FileSettings::leastSeconds, FileSettings::mostSeconds, 1);
    constexpr int folderWidth = 300;
    m_copies = field(copies, QT_TRANSLATE_NOOP("Settings", "The copies are kept in:"), Place::Normal, folderWidth);
    m_copies->setReadOnly(true);  // to see and to copy
    m_copies->setText(QDir::toNativeSeparators(copiesFolder));
    m_copies->setCursorPosition(0);
    m_openCopies = buttonBehind(m_copies, QT_TRANSLATE_NOOP("Settings", "Open the folder"));
    QVBoxLayout *place = group(QT_TRANSLATE_NOOP("Settings", "Settings folder"));
    tick(place, QT_TRANSLATE_NOOP("Settings", "Keep the settings in another folder"));
    buttonBehind(field(place, nullptr, Place::Indented, folderWidth), QT_TRANSLATE_NOOP("Settings", "Browse..."));
    comesLater(place);

    showInUse();
    for (QCheckBox *box : {m_reopen, m_restore, m_unreachable, m_newFile})
        connect(box, &QCheckBox::toggled, this, &StartupPage::take);
    connect(m_seconds, &QSpinBox::valueChanged, this, &StartupPage::take);
    connect(m_openCopies, &QPushButton::clicked, this, &StartupPage::openCopies);
}

void StartupPage::openCopies()
{
    const QString folder = m_copies->text();
    QDir().mkpath(folder);  // the first copy may still have to come
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(folder)))
        askWithMessageBox(this, {.kind = Question::Kind::Error, .title = title(), .text = tr("The folder can't be opened: \"%1\".").arg(folder)});
}

void StartupPage::show(const FileSettings &files)
{
    m_reopen->setChecked(files.reopensFiles);
    m_restore->setChecked(files.restoresUnsaved);
    m_seconds->setValue(files.backupSeconds);
    m_unreachable->setChecked(files.showsUnreachable);
    m_newFile->setChecked(files.opensNewFile);
}

void StartupPage::read(FileSettings &files) const
{
    files.reopensFiles = m_reopen->isChecked();
    files.restoresUnsaved = m_restore->isChecked();
    files.backupSeconds = m_seconds->value();
    files.showsUnreachable = m_unreachable->isChecked();
    files.opensNewFile = m_newFile->isChecked();
}

void StartupPage::showUsable()
{
    setUsable(m_restore, m_reopen->isChecked());
    setUsable(m_unreachable, m_reopen->isChecked());
}

} // namespace chrono_text
