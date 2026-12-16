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

#include "search/search_step.h"

#include "search/regular_expression.h"

#include <array>
#include <utility>
// --- Version ------------------------------------------------------------
// search_step.cpp 0.2.109

// --- Version history ----------------------------------------------------
// v0.2.109: The texts of a step can be changed
// v0.2.107: Initial release

namespace chrono_text {

namespace {

using Action = SearchStep::Action;

const QString actionField = QStringLiteral("Search");
const QString modeField = QStringLiteral("Mode");
const QString extendedMode = QStringLiteral("Extended");
const QString regularMode = QStringLiteral("Regular expression");

constexpr std::array actions{
    std::pair(Action::FindNext, "Find Next"), std::pair(Action::FindPrevious, "Find Previous"), std::pair(Action::Count, "Count"),
    std::pair(Action::FindAll, "Find All in Current Document"), std::pair(Action::FindAllInAll, "Find All in All Opened Documents"),
    std::pair(Action::Replace, "Replace"), std::pair(Action::ReplaceAll, "Replace All"),
    std::pair(Action::ReplaceInAll, "Replace All in All Opened Documents"), std::pair(Action::FindInFiles, "Find in Files"),
    std::pair(Action::ReplaceInFiles, "Replace in Files"), std::pair(Action::MarkAll, "Mark All"), std::pair(Action::ClearMarks, "Clear all marks"),
    std::pair(Action::CopyMarks, "Copy Marked Text"),
};

constexpr std::array texts{
    std::pair("Find what", &SearchOptions::text), std::pair("Replace with", &SearchOptions::replacement), std::pair("Filters", &SearchOptions::filters),
    std::pair("Folder", &SearchOptions::folder),
};

constexpr std::array choices{
    std::pair("In selection", &SearchOptions::isInSelection), std::pair("Backward", &SearchOptions::isBackward),
    std::pair("Whole word", &SearchOptions::isWholeWord), std::pair("Match case", &SearchOptions::matchesCase),
    std::pair("Wrap around", &SearchOptions::wrapsAround), std::pair("Dot matches line endings", &SearchOptions::dotMatchesNewline),
    std::pair("In sub-folders", &SearchOptions::isInSubFolders), std::pair("In hidden folders", &SearchOptions::isInHiddenFolders),
    std::pair("Bookmark line", &SearchOptions::hasBookmarks), std::pair("Purge", &SearchOptions::purgesMarks),
};

} // namespace

QString SearchStep::expressionError() const
{
    if (isOfMarks() || options.mode != SearchMode::RegularExpression || options.text.isEmpty())
        return {};
    return RegularExpression(options.text, options.matchesCase, options.dotMatchesNewline).error();
}

QJsonObject SearchStep::toJson() const
{
    QJsonObject object;
    for (const auto &[each, name] : actions) {
        if (each == action)
            object.insert(actionField, QLatin1String(name));
    }
    for (const auto &[name, text] : texts) {
        if (!(options.*text).isEmpty())
            object.insert(QLatin1String(name), options.*text);
    }
    const SearchOptions defaults;
    for (const auto &[name, choice] : choices) {
        if (options.*choice != defaults.*choice)
            object.insert(QLatin1String(name), options.*choice);
    }
    if (options.mode != SearchMode::Normal)
        object.insert(modeField, options.mode == SearchMode::Extended ? extendedMode : regularMode);
    return object;
}

std::optional<SearchStep> SearchStep::fromJson(const QJsonObject &object)
{
    const QString wanted = object.value(actionField).toString();
    for (const auto &[action, actionName] : actions) {
        if (wanted != QLatin1String(actionName))
            continue;
        SearchStep step{action, {}};
        for (const auto &[name, text] : texts)
            step.options.*text = object.value(QLatin1String(name)).toString();
        for (const auto &[name, choice] : choices)
            step.options.*choice = object.value(QLatin1String(name)).toBool(step.options.*choice);
        const QString mode = object.value(modeField).toString();
        step.options.mode = mode == extendedMode ? SearchMode::Extended : mode == regularMode ? SearchMode::RegularExpression : SearchMode::Normal;
        return step;
    }
    return std::nullopt;
}

} // namespace chrono_text
