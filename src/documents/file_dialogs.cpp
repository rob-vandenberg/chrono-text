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


#include "documents/file_dialogs.h"
#include "chrono/dialog/c_window_blocker.h"

#include "documents/save_dialog.h"
#include "view/kept_window_places.h"

#include <QCoreApplication>
#include <QFileDialog>

// --- Version ------------------------------------------------------------
// file_dialogs.cpp 1.3.180

// --- Version history ----------------------------------------------------
// v1.3.180: This kind of window opens at the size and place where it was left
// v1.2.156: Our own modal in place of Qt's
// v0.1.57: File types per language; Append extension and its setting are one
// v0.0.11: Initial release

namespace chrono_text {

namespace {

QStringList chooseFilesToOpen(QWidget *parent, const QString &folder, const std::vector<FileType> &types)
{
    QFileDialog dialog(parent, QCoreApplication::translate("Documents", "Open"), folder);
    dialog.setOption(QFileDialog::DontUseNativeDialog);
    dialog.setFileMode(QFileDialog::ExistingFiles);
    setFileTypes(dialog, types);
    kept_window_places::keep(&dialog, QStringLiteral("open"));
    if (CWindowBlocker::ask(&dialog) != QDialog::Accepted)
        return {};
    return dialog.selectedFiles();
}

SaveChoice chooseSavePath(QWidget *parent, const QString &title, const QString &suggestedPath, bool isCopy, const SaveTypes &types)
{
    SaveDialog dialog(parent, title, suggestedPath, isCopy, types);
    kept_window_places::keep(&dialog, isCopy ? QStringLiteral("save-copy") : QStringLiteral("save-as"));
    CWindowBlocker::ask(&dialog);
    return dialog.choice();
}

} // namespace

FileDialogs standardFileDialogs()
{
    return {.chooseFilesToOpen = chooseFilesToOpen, .chooseSavePath = chooseSavePath};
}

} // namespace chrono_text
