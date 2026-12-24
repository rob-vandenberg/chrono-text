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

#include "sessions/session_dialogs.h"
#include "chrono/dialog/c_save_file_dialog.h"
#include "chrono/dialog/c_window_blocker.h"

#include "documents/file_window_choices.h"
#include "view/kept_window_places.h"

#include <QCheckBox>
#include <QCoreApplication>
#include <QDir>
#include <QFileDialog>

// --- Version ------------------------------------------------------------
// session_dialogs.cpp 1.3.180

// --- Version history ----------------------------------------------------
// v1.3.180: This kind of window opens at the size and place where it was left
// v1.2.156: Our own modal in place of Qt's
// v0.2.108: The tick box above the name
// v0.2.90: Initial release

namespace chrono_text {

namespace {

QString translated(const char *text)
{
    return QCoreApplication::translate("Sessions", text);
}

void setUp(QFileDialog &dialog, const QString &folder, const QString &extension)
{
    dialog.setOption(QFileDialog::DontUseNativeDialog);
    if (!folder.isEmpty())
        dialog.setDirectory(folder);
    QStringList filters{translated(QT_TRANSLATE_NOOP("Sessions", "All types (*)"))};
    if (!extension.isEmpty())
        filters.prepend(QStringLiteral("%1 (*.%2)").arg(translated(QT_TRANSLATE_NOOP("Sessions", "Session files")), extension));
    dialog.setNameFilters(filters);
}

QString chooseToLoad(QWidget *parent, const QString &folder, const QString &extension)
{
    QFileDialog dialog(parent, translated(QT_TRANSLATE_NOOP("Sessions", "Load Session")));
    setUp(dialog, folder, extension);
    dialog.setFileMode(QFileDialog::ExistingFile);
    kept_window_places::keep(&dialog, QStringLiteral("load-session"));
    return CWindowBlocker::ask(&dialog) == QDialog::Accepted ? dialog.selectedFiles().value(0) : QString();
}

SessionSaveChoice chooseToSave(QWidget *parent, const QString &folder, const QString &extension, bool hasFolders)
{
    CSaveFileDialog dialog(parent, translated(QT_TRANSLATE_NOOP("Sessions", "Save Session")));
    setUp(dialog, folder, extension);
    dialog.setDefaultSuffix(extension.isEmpty() ? QStringLiteral("xml") : extension);
    dialog.selectFile(QStringLiteral("session.") + dialog.defaultSuffix());
    auto *folders = new QCheckBox(translated(QT_TRANSLATE_NOOP("Sessions", "Save Folder as Workspace too")), &dialog);
    folders->setEnabled(hasFolders);
    addChoice(dialog, folders);
    kept_window_places::keep(&dialog, QStringLiteral("save-session"));
    if (CWindowBlocker::ask(&dialog) != QDialog::Accepted)
        return {};
    return {.path = dialog.selectedFiles().value(0), .withFolders = folders->isChecked()};
}

} // namespace

SessionDialogs standardSessionDialogs()
{
    return {.chooseToLoad = chooseToLoad, .chooseToSave = chooseToSave};
}

} // namespace chrono_text
