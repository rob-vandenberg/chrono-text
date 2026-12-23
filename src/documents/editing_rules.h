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

#include <QString>

#include <map>

class QSettings;


// --- Version ------------------------------------------------------------
// editing_rules.h 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v0.2.80: Fold and unfold with the same command
// v0.2.77: Several selections, automatic indent, and selecting between two characters
// v0.2.76: Comments, inserting, clipboard, On Selection, Paste Special and Read-Only
// v0.1.57: Control characters
// v0.1.43: Initial release

namespace chrono_text {

// How the text area answers typing, selecting and copying: what Preferences › Editing › Typing and selecting changes.
// Every value starts at its default.
struct TypingRules {
    static constexpr int mostWordCharacters = 100;

    bool ctrlClickAddsCaret = true;
    bool columnBecomesCarets = true;
    bool caretGoesPastLineEnd = false;
    bool scrollsPastLastLine = true;
    bool copiesWholeLine = true;  // and cuts it, when nothing is selected
    bool keepsSelectionOnRightClick = false;
    bool dragsSelection = true;
    QString extraWordCharacters;
    // Ctrl + double click selects what stands between these two, each one character; without one of them it doesn't.
    QString openingCharacter = QStringLiteral("(");
    QString closingCharacter = QStringLiteral(")");
    bool selectsAcrossLines = false;
    bool keepsControlCharactersOut = true;  // when typing Ctrl and a letter
    bool insertsTimeFirst = true;           // Edit › Insert: the time before the date
    QString dateFormat = QStringLiteral("yyyy-MM-dd HH:mm:ss");  // of Date Time (customized)
    bool foldCommandsSwitch = false;  // fold and unfold with the same command
    bool operator==(const TypingRules &) const = default;
};

struct Indent {
    static constexpr int smallest = 1;
    static constexpr int largest = 99;

    bool hasSpaces = false;  // instead of a tab
    int size = 4;
    bool backspaceRemovesIt = false;  // as a whole
    bool operator==(const Indent &) const = default;
};

// What a new line starts with while typing.
enum class AutomaticIndent { None, Basic, Advanced };

// The indentation of every language: its own, or the general one.
struct Indentation {
    AutomaticIndent automatic = AutomaticIndent::Advanced;
    Indent general;
    std::map<QString, Indent> own;  // by the key of the language in langs.xml

    const Indent &of(const QString &language) const;
    bool operator==(const Indentation &) const = default;
};

// The general indentation, with its own for each language langs.xml gives one (Python and YAML: 4 spaces).
Indentation defaultIndentation();

// The rules the settings keep; a value that is missing or out of its limits is the default.
TypingRules keptTypingRules(const QSettings *settings);
void keepTypingRules(QSettings &settings, const TypingRules &rules);
Indentation keptIndentation(const QSettings *settings);
void keepIndentation(QSettings &settings, const Indentation &indentation);

} // namespace chrono_text
