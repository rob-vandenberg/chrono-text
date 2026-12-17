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

#include "documents/file_commands.h"
#include "documents/questions.h"
#include "settings/settings_folder.h"

#include <QButtonGroup>
#include <QDesktopServices>
#include <QDir>
#include <QLineEdit>
#include <QPushButton>
#include <QUrl>
#include <QCheckBox>
#include <QSpinBox>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// startup_page.cpp 0.3.126

// --- Version history ----------------------------------------------------
// v0.3.126: More than one instance
// v0.2.98: The fields for folders take the room in their row
// v0.2.93: The folder of the settings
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
    m_copies = wideField(copies, QT_TRANSLATE_NOOP("Settings", "Copies are kept in:"));
    m_copies->setReadOnly(true);  // to see and to copy
    m_copies->setText(QDir::toNativeSeparators(copiesFolder));
    m_copies->setCursorPosition(0);
    m_openCopies = buttonBehind(m_copies, QT_TRANSLATE_NOOP("Settings", "Open the folder"));
    QVBoxLayout *place = group(QT_TRANSLATE_NOOP("Settings", "Settings folder"));
    m_isElsewhere = tick(place, QT_TRANSLATE_NOOP("Settings", "Keep the settings in another folder"));
    m_settingsFolder = wideField(place, nullptr, Place::Indented);
    m_browse = buttonBehind(m_settingsFolder, QT_TRANSLATE_NOOP("Settings", "Browse..."));
    m_savedFolder = settings_folder::chosen();
    showSettingsFolder(m_savedFolder);
    QVBoxLayout *instances = group(QT_TRANSLATE_NOOP("Settings", "More than one instance"));
    m_instances = choice(instances, {QT_TRANSLATE_NOOP("Settings", "One instance"), QT_TRANSLATE_NOOP("Settings", "Always a new instance"),
                                     QT_TRANSLATE_NOOP("Settings", "Open a session in a new instance (and save the session automatically on exit)")}, 0);

    showInUse();
    for (QCheckBox *box : {m_reopen, m_restore, m_unreachable, m_newFile})
        connect(box, &QCheckBox::toggled, this, &StartupPage::take);
    connect(m_seconds, &QSpinBox::valueChanged, this, &StartupPage::take);
    connect(m_instances, &QButtonGroup::idToggled, this, [this](int, bool isOn) {
        if (isOn)
            take();
    });
    const auto showWanted = [this] {
        showUsable();
        emit changed();
    };
    connect(m_isElsewhere, &QCheckBox::toggled, this, showWanted);
    connect(m_settingsFolder, &QLineEdit::textChanged, this, showWanted);
    connect(m_browse, &QPushButton::clicked, this, [this] {
        if (const QString folder = chooseFolder(QT_TRANSLATE_NOOP("Settings", "Settings folder"), m_settingsFolder->text()); !folder.isEmpty())
            m_settingsFolder->setText(folder);
    });
    connect(m_openCopies, &QPushButton::clicked, this, &StartupPage::openCopies);
}

void StartupPage::showSettingsFolder(const QString &folder)
{
    m_isElsewhere->setChecked(!folder.isEmpty());
    m_settingsFolder->setText(folder);
}

QString StartupPage::wantedFolder() const
{
    QString folder = m_isElsewhere->isChecked() ? m_settingsFolder->text().trimmed() : QString();
    if (folder == QLatin1String("~") || folder.startsWith(QLatin1String("~/")))
        folder.replace(0, 1, QDir::homePath());
    if (!folder.isEmpty())
        folder = QDir::cleanPath(folder);
    return folder == QDir::cleanPath(settings_folder::home()) ? QString() : folder;
}

bool StartupPage::hasChanges() const
{
    return FilesPage::hasChanges() || wantedFolder() != m_savedFolder;
}

void StartupPage::save()
{
    FilesPage::save();
    if (wantedFolder() != m_savedFolder)
        saveSettingsFolder();
}

void StartupPage::revert()
{
    FilesPage::revert();
    showSettingsFolder(m_savedFolder);
}

void StartupPage::restoreDefaults()
{
    FilesPage::restoreDefaults();
    showSettingsFolder({});
}

void StartupPage::saveSettingsFolder()
{
    const QString folder = wantedFolder();
    const QString target = folder.isEmpty() ? QDir::cleanPath(settings_folder::home()) : folder;
    const auto refuse = [this](const QString &text) {
        files().askQuestion({.kind = Question::Kind::Error, .title = title(), .text = text});
        showSettingsFolder(m_savedFolder);
    };
    if (!settings_folder::canTake(target)) {
        refuse(tr("The settings can't be kept in \"%1\": nothing can be written there.").arg(target));
        return;
    }
    bool takesCopy = true;
    // The folder in use, chosen again before a new start: there is nothing to copy or to ask.
    const bool isInUse = QDir::cleanPath(settings_folder::folder()) == target || (folder.isEmpty() && settings_folder::isAway());
    if (!isInUse && settings_folder::hasSettings(target)) {
        const Answer answer = files().askQuestion({.title = title(),
                                                   .text = tr("\"%1\" holds settings of Chrono Text already. Which do you want to use?\nThe settings of now would replace those in the folder.").arg(target),
                                                   .answers = {Answer::ThoseOfNow, Answer::ThoseInFolder, Answer::Cancel},
                                                   .defaultAnswer = Answer::ThoseInFolder});
        if (answer == Answer::Cancel) {
            showSettingsFolder(m_savedFolder);
            return;
        }
        takesCopy = answer == Answer::ThoseOfNow;
    }
    if (!settings_folder::choose(folder, takesCopy)) {
        refuse(tr("The choice of the folder can't be kept: your home folder can't be written."));
        return;
    }
    m_savedFolder = folder;
    showSettingsFolder(folder);
    files().askQuestion({.kind = Question::Kind::Information, .title = title(),
                         .text = folder.isEmpty() ? tr("From the next start of Chrono Text on, the settings are on this computer again.")
                                                  : tr("From the next start of Chrono Text on, the settings are in \"%1\".").arg(folder)});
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
    m_instances->button(static_cast<int>(files.instances))->setChecked(true);
}

void StartupPage::read(FileSettings &files) const
{
    files.reopensFiles = m_reopen->isChecked();
    files.restoresUnsaved = m_restore->isChecked();
    files.backupSeconds = m_seconds->value();
    files.showsUnreachable = m_unreachable->isChecked();
    files.opensNewFile = m_newFile->isChecked();
    files.instances = static_cast<FileSettings::Instances>(m_instances->checkedId());
}

void StartupPage::showUsable()
{
    setUsable(m_restore, m_reopen->isChecked());
    setUsable(m_unreachable, m_reopen->isChecked());
    setUsable(m_settingsFolder, m_isElsewhere->isChecked());
    m_browse->setEnabled(m_isElsewhere->isChecked());
}

} // namespace chrono_text
