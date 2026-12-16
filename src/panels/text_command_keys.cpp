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

#include "panels/text_command_keys.h"

#include <QAction>
#include <QApplication>
#include <QEvent>

#include <utility>

// --- Version ------------------------------------------------------------
// text_command_keys.cpp 0.2.106

// --- Version history ----------------------------------------------------
// v0.2.106: Playback of a macro
// v0.2.89: Only from the text, whatever field has the keyboard
// v0.2.87: Initial release

namespace chrono_text {

bool changesText(Command command)
{
    switch (command) {
    case Command::Undo:
    case Command::Redo:
    case Command::Cut:
    case Command::Paste:
    case Command::Delete:
    case Command::Uppercase:
    case Command::Lowercase:
    case Command::ColumnEditor:
    case Command::CustomText:
    case Command::CutBookmarkedLines:
    case Command::ReplaceBookmarkedLines:
    case Command::RemoveBookmarkedLines:
    case Command::RemoveOtherLines:
    case Command::IncreaseLineIndent:
    case Command::DecreaseLineIndent:
    case Command::ProperCase:
    case Command::ProperCaseBlend:
    case Command::SentenceCase:
    case Command::SentenceCaseBlend:
    case Command::InvertCase:
    case Command::RandomCase:
    case Command::DuplicateLine:
    case Command::RemoveDuplicateLines:
    case Command::RemoveConsecutiveDuplicateLines:
    case Command::SplitLines:
    case Command::JoinLines:
    case Command::MoveLineUp:
    case Command::MoveLineDown:
    case Command::RemoveEmptyLines:
    case Command::RemoveBlankLines:
    case Command::InsertLineAbove:
    case Command::InsertLineBelow:
    case Command::ReverseLines:
    case Command::RandomizeLines:
    case Command::SortCharacterAscending:
    case Command::SortCharacterIgnoringCaseAscending:
    case Command::SortLocaleAscending:
    case Command::SortIntegersAscending:
    case Command::SortDecimalCommaAscending:
    case Command::SortDecimalDotAscending:
    case Command::SortLengthAscending:
    case Command::SortCharacterDescending:
    case Command::SortCharacterIgnoringCaseDescending:
    case Command::SortLocaleDescending:
    case Command::SortIntegersDescending:
    case Command::SortDecimalCommaDescending:
    case Command::SortDecimalDotDescending:
    case Command::SortLengthDescending:
    case Command::TrimTrailing:
    case Command::TrimLeading:
    case Command::TrimBoth:
    case Command::EndingsToSpaces:
    case Command::TrimBothAndEndingsToSpaces:
    case Command::TabsToSpaces:
    case Command::SpacesToTabs:
    case Command::LeadingSpacesToTabs:
    case Command::ToggleLineComment:
    case Command::AddLineComment:
    case Command::RemoveLineComment:
    case Command::AddBlockComment:
    case Command::RemoveBlockComment:
    case Command::InsertShortDate:
    case Command::InsertLongDate:
    case Command::InsertOwnDate:
    case Command::RedactSelection:
    case Command::PasteHtml:
    case Command::PasteRtf:
    case Command::CutBinary:
    case Command::PasteBinary:
    case Command::FunctionCompletion:
    case Command::WordCompletion:
    case Command::PathCompletion:
    case Command::PlayMacro:
        return true;
    default:
        return false;
    }
}

TextCommandKeys::TextCommandKeys(std::function<bool(const QWidget *)> isText, QObject *parent)
    : QObject(parent)
    , m_isText(std::move(isText))
{
}

void TextCommandKeys::guard(QAction *item)
{
    item->installEventFilter(this);  // once, however often it is asked
}

bool TextCommandKeys::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() != QEvent::Shortcut)
        return QObject::eventFilter(watched, event);
    const QWidget *widget = QApplication::focusWidget();
    return widget != nullptr && !m_isText(widget);
}

} // namespace chrono_text
