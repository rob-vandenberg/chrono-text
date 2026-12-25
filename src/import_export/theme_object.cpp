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

#include "import_export/theme_object.h"

#include "editor_themes/theme_files.h"
#include "editor_themes/theme_json.h"

#include <QJsonDocument>

// --- Version ------------------------------------------------------------
// theme_object.cpp 2.0.187

// --- Version history ----------------------------------------------------
// v2.0.187: New: one import and one export for every Chrono program

namespace chrono_text {

namespace {

const QString field = QStringLiteral("editor-theme");
// Only between the reading of a file and its import, never in a file.
const QString olderField = QStringLiteral("Older theme");
} // namespace

namespace theme_object {

QJsonObject from(const LayeredTheme &theme)
{
    return QJsonDocument::fromJson(theme_json::write(theme)).object().value(field).toObject();
}

QJsonObject ofOlder(const QByteArray &text)
{
    return {{olderField, QString::fromLatin1(text.toBase64())}};
}

std::optional<LayeredTheme> read(const QJsonObject &theme, const QString &file)
{
    if (theme.contains(olderField))
        return theme_files::from(QByteArray::fromBase64(theme.value(olderField).toString().toLatin1()), file);
    return theme_files::from(QJsonDocument(QJsonObject{{field, theme}}).toJson(), file);
}

} // namespace theme_object

} // namespace chrono_text
