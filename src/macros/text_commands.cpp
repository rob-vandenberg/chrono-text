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

#include "text_commands.h"

#include <Scintilla.h>

#include <QCoreApplication>
#include <algorithm>
#include <array>
// --- Version ------------------------------------------------------------
// text_commands.cpp 0.2.107

// --- Version history ----------------------------------------------------
// v0.2.107: Initial release

namespace chrono_text {

namespace text_commands {

namespace {

struct Command {
    int message;
    const char *id;
    const char *name;
};

const QString group = QStringLiteral("Text area/");

constexpr std::array commands = std::to_array<Command>({
    {SCI_CLEARALL, "CLEARALL", QT_TRANSLATE_NOOP("TextArea", "Delete everything")},
    {SCI_FORMFEED, "FORMFEED", QT_TRANSLATE_NOOP("TextArea", "Insert a page break")},
    {SCI_WORDRIGHTEXTEND, "WORDRIGHTEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select to the start of the next word")},
    {SCI_WORDLEFTEND, "WORDLEFTEND", QT_TRANSLATE_NOOP("TextArea", "Move to the end of the previous word")},
    {SCI_WORDLEFTENDEXTEND, "WORDLEFTENDEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select to the end of the previous word")},
    {SCI_WORDRIGHTEND, "WORDRIGHTEND", QT_TRANSLATE_NOOP("TextArea", "Move to the end of the next word")},
    {SCI_HOME, "HOME", QT_TRANSLATE_NOOP("TextArea", "Move to the first column of the line")},
    {SCI_HOMEEXTEND, "HOMEEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select to the first column of the line")},
    {SCI_HOMERECTEXTEND, "HOMERECTEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select a column to the first column of the line")},
    {SCI_HOMEDISPLAYEXTEND, "HOMEDISPLAYEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select to the start of the line on the screen")},
    {SCI_HOMEWRAP, "HOMEWRAP", QT_TRANSLATE_NOOP("TextArea", "Move to the first column of the line, or of the line on the screen")},
    {SCI_HOMEWRAPEXTEND, "HOMEWRAPEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select to the first column of the line, or of the line on the screen")},
    {SCI_VCHOME, "VCHOME", QT_TRANSLATE_NOOP("TextArea", "Move to the start of the whole line")},
    {SCI_VCHOMEEXTEND, "VCHOMEEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select to the start of the whole line")},
    {SCI_VCHOMEDISPLAY, "VCHOMEDISPLAY", QT_TRANSLATE_NOOP("TextArea", "Move to the start of the text on the screen line")},
    {SCI_VCHOMEDISPLAYEXTEND, "VCHOMEDISPLAYEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select to the start of the text on the screen line")},
    {SCI_LINEEND, "LINEEND", QT_TRANSLATE_NOOP("TextArea", "Move to the end of the whole line")},
    {SCI_LINEENDEXTEND, "LINEENDEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select to the end of the whole line")},
    {SCI_LINEENDDISPLAYEXTEND, "LINEENDDISPLAYEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select to the end of the line on the screen")},
    {SCI_STUTTEREDPAGEUP, "STUTTEREDPAGEUP", QT_TRANSLATE_NOOP("TextArea", "Move to the top of the page, then a page up")},
    {SCI_STUTTEREDPAGEUPEXTEND, "STUTTEREDPAGEUPEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select to the top of the page, then a page up")},
    {SCI_STUTTEREDPAGEDOWN, "STUTTEREDPAGEDOWN", QT_TRANSLATE_NOOP("TextArea", "Move to the bottom of the page, then a page down")},
    {SCI_STUTTEREDPAGEDOWNEXTEND, "STUTTEREDPAGEDOWNEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select to the bottom of the page, then a page down")},
    {SCI_LINEINDENT, "LINEINDENT", QT_TRANSLATE_NOOP("TextArea", "Indent the lines")},
    {SCI_LINEDEDENT, "LINEDEDENT", QT_TRANSLATE_NOOP("TextArea", "Indent the lines less")},
    {SCI_DELWORDRIGHTEND, "DELWORDRIGHTEND", QT_TRANSLATE_NOOP("TextArea", "Delete to the end of the next word")},
    {SCI_LINEDUPLICATE, "LINEDUPLICATE", QT_TRANSLATE_NOOP("TextArea", "Duplicate the line")},
    {SCI_DELETEBACKNOTLINE, "DELETEBACKNOTLINE", QT_TRANSLATE_NOOP("TextArea", "Delete to the left, within the line")},
    {SCI_VERTICALCENTRECARET, "VERTICALCENTRECARET", QT_TRANSLATE_NOOP("TextArea", "Scroll the caret to the middle")},
    {SCI_SCROLLTOSTART, "SCROLLTOSTART", QT_TRANSLATE_NOOP("TextArea", "Scroll to the start of the text")},
    {SCI_SCROLLTOEND, "SCROLLTOEND", QT_TRANSLATE_NOOP("TextArea", "Scroll to the end of the text")},
    {SCI_SCROLLCARET, "SCROLLCARET", QT_TRANSLATE_NOOP("TextArea", "Scroll to the caret")},
    {SCI_MOVECARETINSIDEVIEW, "MOVECARETINSIDEVIEW", QT_TRANSLATE_NOOP("TextArea", "Move the caret into view")},
    {SCI_SWAPMAINANCHORCARET, "SWAPMAINANCHORCARET", QT_TRANSLATE_NOOP("TextArea", "Swap the two ends of the selection")},
    {SCI_ROTATESELECTION, "ROTATESELECTION", QT_TRANSLATE_NOOP("TextArea", "Go to the next selection")},
});

const Command *find(const QString &command)
{
    const auto found = std::find_if(commands.begin(), commands.end(), [&command](const Command &each) { return command == group + QLatin1String(each.id); });
    return found == commands.end() ? nullptr : &*found;
}

} // namespace

QString ofMessage(int message)
{
    const auto found = std::find_if(commands.begin(), commands.end(), [message](const Command &each) { return each.message == message; });
    return found == commands.end() ? QString() : group + QLatin1String(found->id);
}

int messageOf(const QString &command)
{
    const Command *found = find(command);
    return found == nullptr ? 0 : found->message;
}

QString nameOf(const QString &command)
{
    const Command *found = find(command);
    return found == nullptr ? QString() : QCoreApplication::translate("TextArea", found->name);
}

} // namespace text_commands

} // namespace chrono_text
