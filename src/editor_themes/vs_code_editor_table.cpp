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

#include "editor_themes/vs_code_editor_table.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

// --- Version ------------------------------------------------------------
// vs_code_editor_table.cpp 2.0.187

// --- Version history ----------------------------------------------------
// v2.0.187: One import and one export for every Chrono program
// v1.3.186: Initial release

namespace chrono_text {

namespace {

struct Table {
    std::vector<vs_code_editor_table::EditorColor> editor;
    std::vector<vs_code_editor_table::LanguageColor> languages;
};

QStringList namesIn(const QJsonValue &row)
{
    QStringList names;
    for (const QJsonValue &each : row[QLatin1String("names")].toArray())
        names += each.toString();
    return names;
}

Table readTable()
{
    Table table;
    QFile file(QStringLiteral(":/data/vs-code-colors.json"));
    if (!file.open(QIODevice::ReadOnly))
        return table;
    const QJsonObject written = QJsonDocument::fromJson(file.readAll()).object();
    const QString normalText = QStringLiteral("Normal text");
    for (const QJsonValue &row : written.value(QLatin1String("editor")).toArray()) {
        const QString part = row[QLatin1String("part")].toString();
        const QString color = row[QLatin1String("color")].toString();
        table.editor.push_back({part == normalText ? QStringLiteral("Default Style") : part, color.isEmpty() || color == QLatin1String("text"),
                                color.isEmpty() || color == QLatin1String("background"), color == QLatin1String("border"), namesIn(row), row[QLatin1String("importOnly")].toBool()});
    }
    for (const QJsonValue &row : written.value(QLatin1String("languages")).toArray())
        table.languages.push_back({row[QLatin1String("language")].toString(), row[QLatin1String("part")].toInt(), row[QLatin1String("text")].toString(),
                                   row[QLatin1String("background")].toString()});
    return table;
}

const Table &table()
{
    static const Table read = readTable();
    return read;
}

} // namespace

namespace vs_code_editor_table {

const std::vector<EditorColor> &editorColors()
{
    return table().editor;
}

const std::vector<LanguageColor> &languageColors()
{
    return table().languages;
}

} // namespace vs_code_editor_table

} // namespace chrono_text
