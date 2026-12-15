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

#include "documents/file_types.h"

#include "documents/languages.h"

#include <QComboBox>
#include <QCoreApplication>
#include <QFileDialog>

#include <algorithm>

// --- Version ------------------------------------------------------------
// file_types.cpp 0.1.57

// --- Version history ----------------------------------------------------
// v0.1.57: Initial release

namespace chrono_text {

std::vector<FileType> fileTypes(const QStringList &hidden)
{
    // "*" and not "*.*": on Linux many files have no extension, and "*.*" would hide them.
    std::vector<FileType> types{{{}, QCoreApplication::translate("Documents", "All types (*)"), {}}};
    for (const LanguageInfo &language : languages::all()) {
        if (hidden.contains(language.name))
            continue;
        const QStringList extensions = languages::extensionsOf(language.name);
        if (!extensions.isEmpty())
            types.push_back({language.name, languages::longName(language.name) + QStringLiteral(" (*.") + extensions.join(QStringLiteral(";*.")) + QLatin1Char(')'), extensions});
    }
    return types;
}

int fileTypeOf(const std::vector<FileType> &types, const QString &language)
{
    const auto found = std::find_if(types.begin(), types.end(), [&language](const FileType &type) { return type.language == language; });
    return found == types.end() ? 0 : static_cast<int>(found - types.begin());
}

void setFileTypes(QFileDialog &dialog, const std::vector<FileType> &types)
{
    // Qt wants a blank between the patterns; the list shows them as people know them.
    QStringList filters;
    for (const FileType &type : types)
        filters += type.extensions.isEmpty() ? type.text : QString(type.text).replace(QStringLiteral(";*."), QStringLiteral(" *."));
    dialog.setNameFilters(filters);
    if (auto *list = dialog.findChild<QComboBox *>(QStringLiteral("fileTypeCombo")); list != nullptr) {
        for (std::size_t index = 0; index < types.size(); ++index)
            list->setItemText(static_cast<int>(index), types[index].text);
    }
}

} // namespace chrono_text
