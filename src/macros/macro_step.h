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

#include "search/search_step.h"

#include <QJsonObject>
#include <QList>
#include <QString>

#include <cstddef>
#include <optional>

// --- Version ------------------------------------------------------------
// macro_step.h 0.2.107

// --- Version history ----------------------------------------------------
// v0.2.107: Searches
// v0.2.106: Initial release

namespace chrono_text {

// One step of a macro. It has a command, typed characters, or the places of the carets, never a key: so another shortcut breaks no macro.
struct MacroStep {
    // Positions in bytes, as the text area counts them.
    struct Place {
        std::ptrdiff_t anchor = 0;
        std::ptrdiff_t caret = 0;
        bool operator==(const Place &) const = default;
    };

    QString command;      // as KeyboardCommands names it
    bool hasShift = false;  // Shift was held, for a command that does something else then
    QString text;         // else what was typed
    QList<Place> carets;  // else where a click of the mouse put the carets and what it selected
    bool isColumn = false;
    std::optional<SearchStep> search;  // else this, from the Find window

    static MacroStep ofCommand(const QString &id, bool hasShift = false);
    static MacroStep ofText(const QString &typed);
    static MacroStep ofSearch(const SearchStep &search);

    bool operator==(const MacroStep &) const = default;

    // As the settings and our file write it.
    QJsonObject toJson() const;
    // None when it is no step.
    static std::optional<MacroStep> fromJson(const QJsonObject &object);
};

using MacroSteps = QList<MacroStep>;

} // namespace chrono_text
