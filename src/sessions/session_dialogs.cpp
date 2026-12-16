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

#include <QCheckBox>
#include <QCoreApplication>
#include <QDir>
#include <QFileDialog>
#include <QGridLayout>

// --- Version ------------------------------------------------------------
// session_dialogs.cpp 0.2.90

// --- Version history ----------------------------------------------------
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
    return dialog.exec() == QDialog::Accepted ? dialog.selectedFiles().value(0) : QString();
}

SessionSaveChoice chooseToSave(QWidget *parent, const QString &folder, const QString &extension, bool hasFolders)
{
    QFileDialog dialog(parent, translated(QT_TRANSLATE_NOOP("Sessions", "Save Session")));
    setUp(dialog, folder, extension);
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setFileMode(QFileDialog::AnyFile);
    dialog.setDefaultSuffix(extension.isEmpty() ? QStringLiteral("xml") : extension);
    dialog.selectFile(QStringLiteral("session.") + dialog.defaultSuffix());
    auto *folders = new QCheckBox(translated(QT_TRANSLATE_NOOP("Sessions", "Save Folder as Workspace too")), &dialog);
    folders->setEnabled(hasFolders);
    if (auto *grid = qobject_cast<QGridLayout *>(dialog.layout()))
        grid->addWidget(folders, grid->rowCount(), 0, 1, grid->columnCount());
    if (dialog.exec() != QDialog::Accepted)
        return {};
    return {.path = dialog.selectedFiles().value(0), .withFolders = folders->isChecked()};
}

} // namespace

SessionDialogs standardSessionDialogs()
{
    return {.chooseToLoad = chooseToLoad, .chooseToSave = chooseToSave};
}

} // namespace chrono_text
