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

#include "documents/file_types.h"

#include <QString>
#include <QStringList>

#include <functional>
#include <optional>
#include <vector>

class QWidget;

// --- Version ------------------------------------------------------------
// file_dialogs.h 0.1.57

// --- Version history ----------------------------------------------------
// v0.1.57: File types per language; Append extension and its setting are one
// v0.0.11: Initial release

namespace chrono_text {

// What the save dialog gave: the path, empty when cancelled, for a copy whether to open it afterwards, and "Append extension"
// when the user changed it, also when cancelled.
struct SaveChoice {
    QString path;
    bool openCopy = false;
    std::optional<bool> appendsExtension = std::nullopt;
};

// The file types of a save dialog, and how it starts.
struct SaveTypes {
    std::vector<FileType> all;
    int ofLanguage = 0;          // the type of the document's language
    bool startsWithAll = false;  // whatever "Append extension" says
    bool appendsExtension = true;
};

// The dialogs that ask for files. The tests put their own in their place, which answer without a window.
struct FileDialogs {
    // The files chosen to open, starting in `folder`; empty when cancelled.
    std::function<QStringList(QWidget *parent, const QString &folder, const std::vector<FileType> &types)> chooseFilesToOpen;
    // `title` is "Save As" or "Save a Copy As"; `suggestedPath` the file to start from.
    std::function<SaveChoice(QWidget *parent, const QString &title, const QString &suggestedPath, bool isCopy, const SaveTypes &types)> chooseSavePath;
};

// Qt's own file dialogs.
FileDialogs standardFileDialogs();

} // namespace chrono_text
