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

#include "documents/own_words.h"

#include <QStringList>

class QSettings;

// --- Version ------------------------------------------------------------
// language_settings.h 1.2.171

// --- Version history ----------------------------------------------------
// v1.2.171: The section is called Programming Languages
// v1.2.162: Comment: the window is called Preferences
// v0.1.63: The user's own keywords and extensions
// v0.1.56: Initial release

namespace chrono_text {

// What Preferences › Programming Languages changes. Every value starts at its default.
struct LanguageSettings {
    QStringList hidden;  // the languages that are not in the Language menu, by their keys, in the order of languages::all()
    bool isCompact = true;                 // a submenu per letter; off: one list
    bool sqlHasBackslashEscapes = true;    // a quote after a backslash does not end a string in SQL
    own_words::Extensions extensions;      // the user's own
    own_words::Keywords keywords;
    bool operator==(const LanguageSettings &) const = default;
};

LanguageSettings keptLanguageSettings(const QSettings *settings);
void keepLanguageSettings(QSettings &settings, const LanguageSettings &languages);

} // namespace chrono_text
