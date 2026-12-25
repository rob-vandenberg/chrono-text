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

#include "editor_themes/vs_code_table.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>

#include <optional>

// --- Version ------------------------------------------------------------
// vs_code_table.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Initial release

namespace chrono_text {

namespace {

using chrono::ColourRole;

struct Table {
    QJsonObject defaults;
    std::vector<vs_code_table::EditorColor> editor;
    std::vector<vs_code_table::LanguageColor> languages;
    std::vector<vs_code_table::RoleColor> roles;
    std::vector<vs_code_table::BaseColor> bases;
};

QStringList namesIn(const QJsonValue &row)
{
    QStringList names;
    for (const QJsonValue &each : row[QLatin1String("names")].toArray())
        names += each.toString();
    return names;
}

std::optional<ColourRole> roleNamed(const QString &key)
{
    for (int index = 0; index < chrono::colourRoleCount; ++index) {
        if (const auto role = static_cast<ColourRole>(index); chrono::colourRoleKey(role) == key)
            return role;
    }
    return std::nullopt;
}

Table readTable()
{
    Table table;
    QFile file(QStringLiteral(":/data/vs-code-colors.json"));
    if (!file.open(QIODevice::ReadOnly))
        return table;
    const QJsonObject written = QJsonDocument::fromJson(file.readAll()).object();
    table.defaults = written.value(QLatin1String("defaults")).toObject();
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
    for (const QJsonValue &row : written.value(QLatin1String("ui")).toArray()) {
        const std::optional<ColourRole> role = roleNamed(row[QLatin1String("role")].toString());
        const std::optional<ColourRole> behind = roleNamed(row[QLatin1String("behind")].toString());
        if (role && behind)
            table.roles.push_back({*role, namesIn(row), *behind});
    }
    for (const QJsonValue &row : written.value(QLatin1String("base")).toArray()) {
        if (const auto base = chrono::baseColourFromKey(row[QLatin1String("base")].toString()))
            table.bases.push_back({*base, row[QLatin1String("name")].toString()});
    }
    return table;
}

const Table &table()
{
    static const Table read = readTable();
    return read;
}

} // namespace

namespace vs_code_table {

const QJsonObject &defaults()
{
    return table().defaults;
}

const std::vector<EditorColor> &editorColors()
{
    return table().editor;
}

const std::vector<LanguageColor> &languageColors()
{
    return table().languages;
}

const std::vector<RoleColor> &roleColors()
{
    return table().roles;
}

const std::vector<BaseColor> &baseColors()
{
    return table().bases;
}

} // namespace vs_code_table

} // namespace chrono_text
