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


#pragma once

#include <QString>
#include <QStringList>

#include <functional>

class QSettings;
class QWidget;

// --- Version ------------------------------------------------------------
// file_dialogs.h 0.0.11

// --- Version history ----------------------------------------------------
// v0.0.11: Initial release

namespace chrono_text {

// What the save dialog gave: the path, empty when cancelled, and for a copy whether to open it afterwards.
struct SaveChoice {
    QString path;
    bool openCopy = false;
};

// The dialogs that ask for files. The tests put their own in their place, which answer without a window.
struct FileDialogs {
    // The files chosen to open, starting in `folder`; empty when cancelled.
    std::function<QStringList(QWidget *parent, const QString &folder)> chooseFilesToOpen;
    // `title` is "Save As" or "Save a Copy As"; `suggestedPath` the file to start from.
    std::function<SaveChoice(QWidget *parent, const QString &title, const QString &suggestedPath, bool isCopy)> chooseSavePath;
};

// Qt's own file dialogs, the save dialog with the check box "Append extension", whose state `settings` keeps when
// given.
FileDialogs standardFileDialogs(QSettings *settings);

// The filter list of the dialogs: "All types" first.
QStringList fileFilters();

// The name with the first extension of the filter added when it has none, as "Append extension" does.
QString withFilterExtension(const QString &path, const QString &filter);

} // namespace chrono_text
