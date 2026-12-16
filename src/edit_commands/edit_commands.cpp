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

#include "edit_commands/edit_commands.h"

#include "edit_commands/blank_operations.h"
#include "edit_commands/letter_case.h"
#include "edit_commands/line_operations.h"
#include "edit_commands/line_order.h"
#include "edit_commands/split_lines.h"
#include "search/wait_cursor.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

// --- Version ------------------------------------------------------------
// edit_commands.cpp 0.2.75

// --- Version history ----------------------------------------------------
// v0.2.75: Initial release

namespace chrono_text {

std::optional<std::ptrdiff_t> runEditCommand(ScintillaEditBase *area, Command command)
{
    using letter_case::To;
    using line_order::By;
    constexpr Scintilla::sptr_t largeText = 1'000'000;  // bytes
    const WaitCursor cursor(area->send(SCI_GETLENGTH) > largeText);
    switch (command) {
    case Command::IncreaseLineIndent:
        blank_operations::indent(area, true);
        break;
    case Command::DecreaseLineIndent:
        blank_operations::indent(area, false);
        break;
    case Command::ProperCase:
        letter_case::convert(area, To::Proper);
        break;
    case Command::ProperCaseBlend:
        letter_case::convert(area, To::ProperBlend);
        break;
    case Command::SentenceCase:
        letter_case::convert(area, To::Sentence);
        break;
    case Command::SentenceCaseBlend:
        letter_case::convert(area, To::SentenceBlend);
        break;
    case Command::InvertCase:
        letter_case::convert(area, To::Inverted);
        break;
    case Command::RandomCase:
        letter_case::convert(area, To::Random);
        break;
    case Command::DuplicateLine:
        line_operations::duplicate(area);
        break;
    case Command::RemoveDuplicateLines:
        line_operations::removeDuplicates(area, false);
        break;
    case Command::RemoveConsecutiveDuplicateLines:
        line_operations::removeDuplicates(area, true);
        break;
    case Command::SplitLines:
        splitLines(area);
        break;
    case Command::JoinLines:
        line_operations::join(area);
        break;
    case Command::MoveLineUp:
        line_operations::move(area, false);
        break;
    case Command::MoveLineDown:
        line_operations::move(area, true);
        break;
    case Command::RemoveEmptyLines:
        line_operations::removeEmpty(area, false);
        break;
    case Command::RemoveBlankLines:
        line_operations::removeEmpty(area, true);
        break;
    case Command::InsertLineAbove:
        line_operations::insertEmpty(area, false);
        break;
    case Command::InsertLineBelow:
        line_operations::insertEmpty(area, true);
        break;
    case Command::ReverseLines:
        line_order::reverse(area);
        break;
    case Command::RandomizeLines:
        line_order::randomize(area);
        break;
    case Command::SortCharacterAscending:
        return line_order::sort(area, By::Character, false);
    case Command::SortCharacterIgnoringCaseAscending:
        return line_order::sort(area, By::CharacterIgnoringCase, false);
    case Command::SortLocaleAscending:
        return line_order::sort(area, By::Locale, false);
    case Command::SortIntegersAscending:
        return line_order::sort(area, By::Integers, false);
    case Command::SortDecimalCommaAscending:
        return line_order::sort(area, By::DecimalComma, false);
    case Command::SortDecimalDotAscending:
        return line_order::sort(area, By::DecimalDot, false);
    case Command::SortLengthAscending:
        return line_order::sort(area, By::Length, false);
    case Command::SortCharacterDescending:
        return line_order::sort(area, By::Character, true);
    case Command::SortCharacterIgnoringCaseDescending:
        return line_order::sort(area, By::CharacterIgnoringCase, true);
    case Command::SortLocaleDescending:
        return line_order::sort(area, By::Locale, true);
    case Command::SortIntegersDescending:
        return line_order::sort(area, By::Integers, true);
    case Command::SortDecimalCommaDescending:
        return line_order::sort(area, By::DecimalComma, true);
    case Command::SortDecimalDotDescending:
        return line_order::sort(area, By::DecimalDot, true);
    case Command::SortLengthDescending:
        return line_order::sort(area, By::Length, true);
    case Command::TrimTrailing:
        blank_operations::trim(area, false, true);
        break;
    case Command::TrimLeading:
        blank_operations::trim(area, true, false);
        break;
    case Command::TrimBoth:
        blank_operations::trim(area, true, true);
        break;
    case Command::EndingsToSpaces:
        line_operations::endingsToSpaces(area, false);
        break;
    case Command::TrimBothAndEndingsToSpaces:
        line_operations::endingsToSpaces(area, true);
        break;
    case Command::TabsToSpaces:
        blank_operations::tabsToSpaces(area);
        break;
    case Command::SpacesToTabs:
        blank_operations::spacesToTabs(area, false);
        break;
    case Command::LeadingSpacesToTabs:
        blank_operations::spacesToTabs(area, true);
        break;
    default:
        break;
    }
    return std::nullopt;
}

} // namespace chrono_text
