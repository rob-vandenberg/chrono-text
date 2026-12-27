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

#include "user_languages/user_language.h"

#include <QByteArray>
#include <QStringList>

#include <optional>
#include <vector>

// --- Version ------------------------------------------------------------
// user_language_file.h 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

// The files of the languages of the user: XML, in the form of the reference program, which can read ours as we can read its.
namespace chrono_text::user_language_file {

struct Entry {
    UserLanguage language;
    UserLanguageLooks looks;
    bool saysMode = false;  // that it is made for the dark mode

    // Whether its colors are made for the dark mode: as it says, else by the background of normal text.
    bool isDark() const;
};

// Every language in a file that has a name and all its parts; nothing when the text is no such file or is damaged.
std::optional<std::vector<Entry>> read(const QByteArray &text);

// A file with this one language.
QByteArray write(const UserLanguage &language, const UserLanguageLooks &looks);

// The file with this language in the place of the one with that name, or behind the others. Everything else in the file stays as it is. Nothing when the text
// can't be read.
std::optional<QByteArray> withLanguage(const QByteArray &file, const QString &replaced, const UserLanguage &language, const UserLanguageLooks &looks);
// The file without the language with that name; empty when no language is left.
std::optional<QByteArray> withoutLanguage(const QByteArray &file, const QString &name);

} // namespace chrono_text::user_language_file
