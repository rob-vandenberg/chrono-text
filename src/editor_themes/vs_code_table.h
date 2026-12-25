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

#include "chrono/look/colour_table.h"

#include <QJsonObject>
#include <QString>
#include <QStringList>

#include <vector>

// --- Version ------------------------------------------------------------
// vs_code_table.h 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Initial release

namespace chrono_text {

// What data/vs-code-colors.json says of the colors of VS Code. In a list of names the first one that gives a color counts, and a name can have a word
// in front of it (VsCodeColors::first).
namespace vs_code_table {

// A color of the text area, by the name of its part in a theme of this program.
struct EditorColor {
    QString part;
    bool isText = false;
    bool isBackground = false;  // some parts have one color for both
    bool isBorder = false;
    QStringList names;
    bool isImportOnly = false;  // shown nowhere, so it has no color that is worth writing
};

// The colors of a part of one language that has no standard color; "scope " and a scope is what the rows of the theme give to that.
struct LanguageColor {
    QString language;
    int part = 0;
    QString text;
    QString background;
};

struct RoleColor {
    chrono::ColourRole role = chrono::ColourRole::Text;
    QStringList names;
    chrono::ColourRole behind = chrono::ColourRole::WindowBackground;
};

struct BaseColor {
    chrono::BaseColour base = chrono::BaseColour::Text;
    QString name;
};

// What VS Code shows for a color that a theme lacks, by its name, for each kind of theme.
const QJsonObject &defaults();
const std::vector<EditorColor> &editorColors();
const std::vector<LanguageColor> &languageColors();
const std::vector<RoleColor> &roleColors();
const std::vector<BaseColor> &baseColors();

} // namespace vs_code_table

} // namespace chrono_text
