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

#include "step_names.h"

#include "files_on_disk/shown_path.h"
#include "keyboard_commands.h"
#include "text_area_keys.h"
#include "text_commands.h"
// --- Version ------------------------------------------------------------
// step_names.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Paths are shown as Windows writes them
// v0.2.108: Initial release

namespace chrono_text {

StepNames::StepNames(const KeyboardCommands &commands)
{
    for (const CShortcutProgram::Action &action : commands.actions())
        m_commands.insert(action.id, action.id.startsWith(QLatin1String("Text area/")) ? action.name : QStringLiteral("%1 \u203a %2").arg(action.group, action.name));
}

QString StepNames::of(const MacroStep &step) const
{
    if (step.search)
        return ofSearch(*step.search);
    if (!step.command.isEmpty())
        return step.hasShift ? tr("%1, with Shift").arg(ofCommand(step.command)) : ofCommand(step.command);
    return step.carets.isEmpty() ? ofText(step.text) : ofPlaces(step);
}

QString StepNames::ofText(const QString &typed)
{
    QString shown = typed;
    shown.replace(QLatin1Char('\t'), QChar(0x21e5)).replace(QLatin1Char('\n'), QChar(0x21b5)).remove(QLatin1Char('\r'));
    return tr("Type \u201c%1\u201d").arg(shown);
}

QString StepNames::ofCommand(const QString &id) const
{
    if (const QString name = text_commands::nameOf(id); !name.isEmpty())
        return name;
    if (id == QStringLiteral("Text area/") + QLatin1String(text_area_keys::cancelId))
        return tr("Go back to one caret");
    const QString name = m_commands.value(id);
    return name.isEmpty() ? tr("A command that isn't there any more") : name;
}

QString StepNames::ofPlaces(const MacroStep &step)
{
    if (step.isColumn)
        return tr("Select a column");
    if (step.carets.size() > 1)
        return tr("Put %1 carets in the text").arg(step.carets.size());
    const MacroStep::Place place = step.carets.constFirst();
    // The first character of a file is at 1.
    if (place.anchor == place.caret)
        return tr("Put the caret at position %1").arg(place.caret + 1);
    return tr("Select from position %1 to %2").arg(place.anchor + 1).arg(place.caret + 1);
}

QString StepNames::ofSearch(const SearchStep &search)
{
    using Action = SearchStep::Action;
    const SearchOptions &options = search.options;
    const auto with = [&options](const QString &sentence) { return sentence.arg(options.text); };
    const auto change = [&options](const QString &sentence) { return sentence.arg(options.text, options.replacement); };
    switch (search.action) {
    case Action::FindNext:
        return with(tr("Find the next \u201c%1\u201d"));
    case Action::FindPrevious:
        return with(tr("Find the previous \u201c%1\u201d"));
    case Action::Count:
        return with(tr("Count \u201c%1\u201d"));
    case Action::FindAll:
        return with(tr("Find every \u201c%1\u201d"));
    case Action::FindAllInAll:
        return with(tr("Find every \u201c%1\u201d in all tabs"));
    case Action::Replace:
        return change(tr("Replace \u201c%1\u201d with \u201c%2\u201d"));
    case Action::ReplaceAll:
        return change(tr("Replace every \u201c%1\u201d with \u201c%2\u201d"));
    case Action::ReplaceInAll:
        return change(tr("Replace every \u201c%1\u201d with \u201c%2\u201d in all tabs"));
    case Action::FindInFiles:
        return tr("Find \u201c%1\u201d in the files of %2").arg(options.text, shownPath(options.folder));
    case Action::ReplaceInFiles:
        return tr("Replace \u201c%1\u201d with \u201c%2\u201d in the files of %3").arg(options.text, options.replacement, shownPath(options.folder));
    case Action::MarkAll:
        return with(tr("Mark every \u201c%1\u201d"));
    case Action::ClearMarks:
        return tr("Clear all marks");
    case Action::CopyMarks:
        return tr("Copy the marked text");
    }
    return {};
}

} // namespace chrono_text
