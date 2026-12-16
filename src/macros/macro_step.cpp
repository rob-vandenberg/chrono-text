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

#include "macro_step.h"

#include <QJsonArray>
#include <QJsonValue>

// --- Version ------------------------------------------------------------
// macro_step.cpp 0.2.107

// --- Version history ----------------------------------------------------
// v0.2.107: Searches
// v0.2.106: Initial release

namespace chrono_text {

namespace {

const QString commandField = QStringLiteral("Command");
const QString shiftField = QStringLiteral("Shift");
const QString textField = QStringLiteral("Text");
const QString caretField = QStringLiteral("Caret");
const QString columnField = QStringLiteral("Column");
const QString fromField = QStringLiteral("From");
const QString toField = QStringLiteral("To");

} // namespace

MacroStep MacroStep::ofCommand(const QString &id, bool hasShift)
{
    MacroStep step;
    step.command = id;
    step.hasShift = hasShift;
    return step;
}

MacroStep MacroStep::ofText(const QString &typed)
{
    MacroStep step;
    step.text = typed;
    return step;
}

MacroStep MacroStep::ofSearch(const SearchStep &search)
{
    MacroStep step;
    step.search = search;
    return step;
}

QJsonObject MacroStep::toJson() const
{
    if (search)
        return search->toJson();
    if (!command.isEmpty())
        return hasShift ? QJsonObject{{commandField, command}, {shiftField, true}} : QJsonObject{{commandField, command}};
    if (!text.isEmpty())
        return {{textField, text}};
    QJsonArray places;
    for (const Place &place : carets)
        places.append(QJsonObject{{fromField, static_cast<qint64>(place.anchor)}, {toField, static_cast<qint64>(place.caret)}});
    QJsonObject object{{caretField, places}};
    if (isColumn)
        object.insert(columnField, true);
    return object;
}

std::optional<MacroStep> MacroStep::fromJson(const QJsonObject &object)
{
    if (const QString command = object.value(commandField).toString(); !command.isEmpty())
        return ofCommand(command, object.value(shiftField).toBool());
    if (const QString text = object.value(textField).toString(); !text.isEmpty())
        return ofText(text);
    if (const std::optional<SearchStep> search = SearchStep::fromJson(object))
        return ofSearch(*search);
    MacroStep step;
    for (const QJsonValue &each : object.value(caretField).toArray()) {
        const QJsonObject place = each.toObject();
        const qint64 from = place.value(fromField).toInteger(-1);
        const qint64 to = place.value(toField).toInteger(-1);
        if (from < 0 || to < 0)
            return std::nullopt;
        step.carets.append({static_cast<std::ptrdiff_t>(from), static_cast<std::ptrdiff_t>(to)});
    }
    step.isColumn = object.value(columnField).toBool();
    return step.carets.isEmpty() ? std::nullopt : std::optional(step);
}

} // namespace chrono_text
