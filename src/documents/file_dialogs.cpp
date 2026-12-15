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

#include <QCheckBox>
#include <QCoreApplication>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QRegularExpression>
#include <QSettings>

// --- Version ------------------------------------------------------------
// file_dialogs.cpp 0.0.11

// --- Version history ----------------------------------------------------
// v0.0.11: Initial release

namespace chrono_text {

namespace {

const QString appendExtensionKey = QStringLiteral("save-dialog/append-extension");

// Adds a check box below the fields of Qt's own file dialog.
QCheckBox *addCheckBox(QFileDialog &dialog, const QString &text)
{
    auto *checkBox = new QCheckBox(text, &dialog);
    if (auto *grid = qobject_cast<QGridLayout *>(dialog.layout()))
        grid->addWidget(checkBox, grid->rowCount(), 0, 1, grid->columnCount());
    return checkBox;
}

QStringList chooseFilesToOpen(QWidget *parent, const QString &folder)
{
    QFileDialog dialog(parent, QCoreApplication::translate("Documents", "Open"), folder);
    dialog.setOption(QFileDialog::DontUseNativeDialog);
    dialog.setFileMode(QFileDialog::ExistingFiles);
    dialog.setNameFilters(fileFilters());
    if (dialog.exec() != QDialog::Accepted)
        return {};
    return dialog.selectedFiles();
}

SaveChoice chooseSavePath(QSettings *settings, QWidget *parent, const QString &title, const QString &suggestedPath, bool isCopy)
{
    QFileDialog dialog(parent, title);
    dialog.setOption(QFileDialog::DontUseNativeDialog);
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setFileMode(QFileDialog::AnyFile);
    dialog.setNameFilters(fileFilters());
    if (!suggestedPath.isEmpty())
        dialog.selectFile(suggestedPath);
    QCheckBox *appendExtension = addCheckBox(dialog, QCoreApplication::translate("Documents", "Append extension"));
    appendExtension->setChecked(settings != nullptr && settings->value(appendExtensionKey, false).toBool());
    QCheckBox *openCopy = isCopy ? addCheckBox(dialog, QCoreApplication::translate("Documents", "Open the copy after saving")) : nullptr;
    const bool accepted = dialog.exec() == QDialog::Accepted && !dialog.selectedFiles().isEmpty();
    if (settings != nullptr)
        settings->setValue(appendExtensionKey, appendExtension->isChecked());
    if (!accepted)
        return {};
    SaveChoice choice;
    choice.path = dialog.selectedFiles().constFirst();
    if (appendExtension->isChecked())
        choice.path = withFilterExtension(choice.path, dialog.selectedNameFilter());
    choice.openCopy = openCopy != nullptr && openCopy->isChecked();
    return choice;
}

} // namespace

FileDialogs standardFileDialogs(QSettings *settings)
{
    FileDialogs dialogs;
    dialogs.chooseFilesToOpen = chooseFilesToOpen;
    dialogs.chooseSavePath = [settings](QWidget *parent, const QString &title, const QString &suggestedPath, bool isCopy) {
        return chooseSavePath(settings, parent, title, suggestedPath, isCopy);
    };
    return dialogs;
}

QStringList fileFilters()
{
    // "*" and not "*.*": on Linux many files have no extension, and "*.*" would hide them.
    return {QCoreApplication::translate("Documents", "All types (*)")};
}

QString withFilterExtension(const QString &path, const QString &filter)
{
    if (!QFileInfo(path).suffix().isEmpty())
        return path;
    static const QRegularExpression firstExtension(QStringLiteral("\\(\\*\\.([^ )*]+)"));
    const QRegularExpressionMatch match = firstExtension.match(filter);
    if (!match.hasMatch())
        return path;
    return path + QLatin1Char('.') + match.captured(1);
}

} // namespace chrono_text
