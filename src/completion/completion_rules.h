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

#include <array>

class QSettings;

// --- Version ------------------------------------------------------------
// completion_rules.h 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v0.2.79: Initial release

namespace chrono_text {

// Preferences › Editing › Auto-Completion.
struct CompletionRules {
    enum class Kind { Functions, Words, Both };
    static constexpr int mostCharacters = 9;

    bool suggests = true;  // while typing
    Kind kind = Kind::Both;
    int fromCharacter = 1;
    bool ignoresNumbers = true;
    bool hasShortList = false;  // only what begins with the typed text
    bool insertsWithTab = true;
    bool insertsWithEnter = true;
    bool showsParameters = true;

    // Close automatically: ( [ { " ' in this order, the tags of html and xml, and three pairs of the user, each of one character.
    std::array<bool, 5> closes{};
    bool closesTags = false;
    struct Pair {
        QString open;
        QString close;
        bool operator==(const Pair &) const = default;
    };
    std::array<Pair, 3> ownPairs;

    // What stands behind this character when it is typed; empty: nothing.
    QString closingOf(const QString &opening) const;
    bool operator==(const CompletionRules &) const = default;
};

CompletionRules keptCompletionRules(const QSettings *settings);
void keepCompletionRules(QSettings &settings, const CompletionRules &rules);

} // namespace chrono_text
