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

#include "editor_themes/text_theme.h"

#include <QByteArray>
#include <QString>

#include <optional>

// --- Version ------------------------------------------------------------
// theme_folder.h 1.2.160

// --- Version history ----------------------------------------------------
// v1.2.160: Files with clear names and places
// v1.2.155: A theme is a JSON file; also reads the files of other programs
// v0.1.66: The theme in a text
// v0.1.62: A theme that gets another name
// v0.1.61: Initial release

namespace chrono_text {

// The user's own theme files: names for new ones, and files from elsewhere.
namespace theme_folder {

enum class NameProblem { None, Empty, NoFileName, TooLong, Taken };

// What is wrong with a name for a new theme, as the user typed it. `renamed`: the file of the theme that gets it, which may keep its name.
NameProblem problemOf(const QString &typed, const QString &renamed = {});
// The file of a new theme with this name, without its folder.
QString fileOf(const QString &typed);
// The file of the theme that has this name already, whatever its case; empty when there is none.
QString taken(const QString &typed);
// A name that is free: the name with a number behind it.
QString freeName(const QString &name);

enum class FileProblem { None, Unreadable, TooLarge, NoTheme };

struct ThemeFile {
    FileProblem problem = FileProblem::None;
    QByteArray text;
};

// Whether the text of a file from elsewhere is a theme, of this program or of another one; not when it is too large.
bool isTheme(const QByteArray &text);
// The theme in a file of another program, or of this one before version 1.2.155.
std::optional<TextTheme> olderThemeIn(const QByteArray &text);
// The text of a file from elsewhere, when it is a theme.
ThemeFile read(const QString &path);
// Writes beside the old file, which the new one replaces when it is whole. Makes the folder when it isn't there.
bool write(const QString &path, const QByteArray &text);

} // namespace theme_folder

} // namespace chrono_text
