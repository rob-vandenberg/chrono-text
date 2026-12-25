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

#include "editor_themes/layered_theme.h"

#include <QJsonObject>
#include <QString>

#include <optional>

// --- Version ------------------------------------------------------------
// theme_object.h 2.0.187

// --- Version history ----------------------------------------------------
// v2.0.187: New: one import and one export for every Chrono program

namespace chrono_text {

// An editor theme as a file of Export has it: what stands under "editor-theme" in a theme file.
namespace theme_object {

QJsonObject from(const LayeredTheme &theme);
// The text of a theme file that is no JSON. What becomes of it depends on the theme whose name it gets.
QJsonObject ofOlder(const QByteArray &text);
// As it is in the theme file with this name; nothing when it is damaged.
std::optional<LayeredTheme> read(const QJsonObject &theme, const QString &file);

} // namespace theme_object

} // namespace chrono_text
