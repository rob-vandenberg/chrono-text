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

#include "search/search_options.h"

#include <QJsonObject>
#include <optional>
// --- Version ------------------------------------------------------------
// search_step.h 0.2.109

// --- Version history ----------------------------------------------------
// v0.2.109: The texts of a step can be changed
// v0.2.107: Initial release

namespace chrono_text {

// A search or replacement as the Find window does it, with everything that was chosen there.
struct SearchStep {
    enum class Action {
        FindNext, FindPrevious, Count, FindAll, FindAllInAll, Replace, ReplaceAll, ReplaceInAll, FindInFiles, ReplaceInFiles, MarkAll, ClearMarks,
        CopyMarks
    };
    Action action = Action::FindNext;
    SearchOptions options;

    // Whether it works in more tabs than the current one.
    bool isInMoreTabs() const { return action == Action::ReplaceInAll || action == Action::ReplaceInFiles; }
    bool isOfMarks() const { return action == Action::ClearMarks || action == Action::CopyMarks; }
    bool replaces() const { return action == Action::Replace || action == Action::ReplaceAll || isInMoreTabs(); }
    // Why its regular expression is a wrong one; empty when it isn't, or in another mode.
    QString expressionError() const;
    bool operator==(const SearchStep &) const = default;

    // As a macro is written. Only what differs from the defaults is in it.
    QJsonObject toJson() const;
    // None when it is no search.
    static std::optional<SearchStep> fromJson(const QJsonObject &object);
};

} // namespace chrono_text
