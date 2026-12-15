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

#include <QStringList>

#include <vector>

class QFileDialog;

// --- Version ------------------------------------------------------------
// file_types.h 0.1.57

// --- Version history ----------------------------------------------------
// v0.1.57: Initial release

namespace chrono_text {

// What the file dialogs can choose from: every file, or those of one language.
struct FileType {
    QString language;  // its key; empty for "All types"
    QString text;      // as the list shows it: "Python file (*.py;*.pyw)"
    QStringList extensions;
};

// "All types" first, then the languages in the order of the Language menu, without `hidden` and without those that have no
// extension. The extensions of langs.xml come first, then those the theme adds.
std::vector<FileType> fileTypes(const QStringList &hidden);
// The place of the language in `types`; 0, "All types", when it isn't there.
int fileTypeOf(const std::vector<FileType> &types, const QString &language);
// Fills the list of Qt's own dialog.
void setFileTypes(QFileDialog &dialog, const std::vector<FileType> &types);

} // namespace chrono_text
