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

#include "import_export/added_macros.h"

#include "import_export/command_numbers.h"

#include "macros/text_commands.h"
#include "text_area_keys.h"

#include <Scintilla.h>

#include <QCoreApplication>
#include <QHash>
#include <optional>
// --- Version ------------------------------------------------------------
// added_macros.cpp 2.0.195

// --- Version history ----------------------------------------------------
// v2.0.195: The macro commands are no steps
// v0.2.107: Initial release

namespace chrono_text {

namespace added_macros {

namespace {

// The kinds of steps in the file.
enum Type { TextCommand = 0, TextCommandWithText = 1, MenuItem = 2, Search = 3 };

// The pieces of a search, by their number in the file.
enum Piece {
    FindWhat = 1601, ReplaceWith = 1602, Mode = 1625, Filters = 1652, Folder = 1653, Begin = 1700, Go = 1701, Choices = 1702
};

// No page shows this one as a command.
const QString cancel = QStringLiteral("Text area/") + QLatin1String(text_area_keys::cancelId);

QString text(const char *sentence)
{
    return QCoreApplication::translate("Import", sentence);
}

// The command for a message of the text component, beside those of command_numbers.
QString commandFor(int message)
{
    static const QHash<int, const char *> items{
        {SCI_CUT, "Edit/Cut"}, {SCI_CUTALLOWLINE, "Edit/Cut"}, {SCI_COPY, "Edit/Copy"}, {SCI_COPYALLOWLINE, "Edit/Copy"}, {SCI_PASTE, "Edit/Paste"},
        {SCI_LOWERCASE, "Edit/Convert Case to/lowercase"}, {SCI_UPPERCASE, "Edit/Convert Case to/UPPERCASE"},
        {SCI_MOVESELECTEDLINESUP, "Edit/Line Operations/Move Up Current Line"}, {SCI_MOVESELECTEDLINESDOWN, "Edit/Line Operations/Move Down Current Line"},
        {SCI_LINEREVERSE, "Edit/Line Operations/Reverse Line Order"},
    };
    const char *item = items.value(message);
    if (item != nullptr)
        return QString::fromLatin1(item);
    if (message == SCI_CANCEL)
        return cancel;
    const QString other = text_commands::ofMessage(message);
    return other.isEmpty() ? command_numbers::ofTextArea(message) : other;
}

// What a menu item is called that Chrono Text doesn't have, so that the user can find it there.
QString nameOfMenuItem(qint64 number)
{
    static const QHash<qint64, const char *> names{
        {42026, "View > Text Direction RTL"}, {42027, "View > Text Direction LTR"},
        {48501, "Tools > MD5 > Generate..."}, {48502, "Tools > MD5 > Generate from files..."}, {48503, "Tools > MD5 > Generate from selection into clipboard"},
        {48507, "Tools > SHA-1 > Generate..."}, {48508, "Tools > SHA-1 > Generate from files..."}, {48509, "Tools > SHA-1 > Generate from selection into clipboard"},
        {48504, "Tools > SHA-256 > Generate..."}, {48505, "Tools > SHA-256 > Generate from files..."},
        {48506, "Tools > SHA-256 > Generate from selection into clipboard"}, {48510, "Tools > SHA-512 > Generate..."},
        {48511, "Tools > SHA-512 > Generate from files..."}, {48512, "Tools > SHA-512 > Generate from selection into clipboard"},
        {46250, "Language > Define your language..."}, {46180, "Language > User-Defined"},
        {42018, "Macro > Start Recording"}, {42019, "Macro > Stop Recording"}, {42021, "Macro > Playback"}, {42025, "Macro > Save Current Recorded Macro..."},
        {42032, "Macro > Run a Macro Multiple Times..."}, {49000, "Run > Run..."},
        {11001, "Window > Windows..."}, {11002, "Window > Sort By > Name A to Z"}, {11003, "Window > Sort By > Name Z to A"},
        {11004, "Window > Sort By > Path A to Z"}, {11005, "Window > Sort By > Path Z to A"}, {11006, "Window > Sort By > Type A to Z"},
        {11007, "Window > Sort By > Type Z to A"}, {11008, "Window > Sort By > Content Length Ascending"}, {11009, "Window > Sort By > Content Length Descending"},
        {11010, "Window > Sort By > Modified Time Ascending"}, {11011, "Window > Sort By > Modified Time Descending"},
    };
    const char *name = names.value(number);
    return name != nullptr ? QString::fromLatin1(name) : text(QT_TRANSLATE_NOOP("Import", "menu command %1")).arg(number);
}

class Reader
{
public:
    explicit Reader(const std::function<bool(const QString &id)> &isCommand) : m_isCommand(isCommand) {}

    void take(const Action &action)
    {
        const bool endsLine = std::exchange(m_endsLine, false);
        switch (action.type) {
        case TextCommand:
            takeTextCommand(action);
            break;
        case TextCommandWithText:
            takeText(action, endsLine);
            break;
        case MenuItem:
            // No macro records, runs or saves a macro.
            if (const QString id = command_numbers::ofMenuItem(static_cast<int>(action.first)); id.startsWith(QLatin1String("Macro/")) || !command(id))
                leave(nameOfMenuItem(action.first));
            break;
        case Search:
            takeSearch(action);
            break;
        default:
            break;
        }
    }
    const Steps &result() const { return m_result; }

private:
    bool command(const QString &id)
    {
        if (id.isEmpty() || (!m_isCommand(id) && id != cancel && text_commands::messageOf(id) == 0))
            return false;
        m_result.steps.append(MacroStep::ofCommand(id));
        return true;
    }
    void leave(const QString &name)
    {
        if (!m_result.left.contains(name))
            m_result.left.append(name);
    }
    void leaveTextCommand(int message)
    {
        const char *name = message == SCI_GOTOLINE     ? QT_TRANSLATE_NOOP("Import", "go to a line")
                           : message == SCI_INSERTTEXT ? QT_TRANSLATE_NOOP("Import", "insert text at another place")
                           : message == SCI_APPENDTEXT ? QT_TRANSLATE_NOOP("Import", "add text at the end of the file")
                                                       : nullptr;
        leave(name != nullptr ? text(name) : text(QT_TRANSLATE_NOOP("Import", "text command %1")).arg(message));
    }

    void takeTextCommand(const Action &action)
    {
        if (action.message == SCI_GOTOPOS && action.first >= 0) {
            MacroStep step;
            step.carets.append({static_cast<std::ptrdiff_t>(action.first), static_cast<std::ptrdiff_t>(action.first)});
            m_result.steps.append(step);
        } else if (action.message != SCI_SEARCHANCHOR && !command(commandFor(action.message))) {  // the anchor is where Find Next begins anyway
            leaveTextCommand(action.message);
        }
    }

    void takeText(const Action &action, bool endsLine)
    {
        if (action.message == SCI_SEARCHNEXT || action.message == SCI_SEARCHPREV) {
            const auto flags = action.first;
            SearchStep step{action.message == SCI_SEARCHNEXT ? SearchStep::Action::FindNext : SearchStep::Action::FindPrevious, {}};
            step.options.text = action.text;
            step.options.isBackward = action.message == SCI_SEARCHPREV;
            step.options.wrapsAround = false;
            step.options.isWholeWord = (flags & SCFIND_WHOLEWORD) != 0;
            step.options.matchesCase = (flags & SCFIND_MATCHCASE) != 0;
            step.options.mode = (flags & SCFIND_REGEXP) != 0 ? SearchMode::RegularExpression : SearchMode::Normal;
            if (!action.text.isEmpty())
                m_result.steps.append(MacroStep::ofSearch(step));
        } else if (action.message == SCI_REPLACESEL || action.message == SCI_ADDTEXT) {
            type(action.text, endsLine);
        } else {
            leaveTextCommand(action.message);
        }
    }

    // A line ending is a new line in the line ending of the file. Its two characters can be two steps.
    void type(const QString &typed, bool endsLine)
    {
        if (endsLine && typed == QLatin1String("\n"))
            return;
        m_endsLine = typed == QLatin1String("\r");
        const QStringList lines = QString(typed).replace(QLatin1String("\r\n"), QLatin1String("\n")).replace(u'\r', u'\n').split(u'\n');
        for (qsizetype index = 0; index < lines.size(); ++index) {
            if (index > 0)
                command(command_numbers::ofTextArea(SCI_NEWLINE));
            if (lines[index].isEmpty())
                continue;
            const bool goesOn = !m_result.steps.isEmpty() && !m_result.steps.constLast().text.isEmpty();
            goesOn ? static_cast<void>(m_result.steps.last().text.append(lines[index])) : m_result.steps.append(MacroStep::ofText(lines[index]));
        }
    }

    void takeSearch(const Action &action)
    {
        switch (action.message) {
        case Begin:
            m_search = {};
            m_search.wrapsAround = false;
            m_search.isBackward = true;  // unless the choices say forward
            m_search.isInSubFolders = false;
            break;
        case FindWhat:
            m_search.text = action.text;
            break;
        case ReplaceWith:
            m_search.replacement = action.text;
            break;
        case Filters:
            m_search.filters = action.text;
            break;
        case Folder:
            m_search.folder = action.text;
            break;
        case Mode:
            m_search.mode = action.second == 1 ? SearchMode::Extended : action.second == 2 ? SearchMode::RegularExpression : SearchMode::Normal;
            break;
        case Choices: {
            const auto has = [&action](int choice) { return (action.second & choice) != 0; };
            m_search.isWholeWord = has(1);
            m_search.matchesCase = has(2);
            m_search.purgesMarks = has(4);
            m_search.hasBookmarks = has(16);
            m_search.isInSubFolders = has(32);
            m_search.isInHiddenFolders = has(64);
            m_search.isInSelection = has(128);
            m_search.wrapsAround = has(256);
            m_search.isBackward = !has(512);
            m_search.dotMatchesNewline = has(1024);
            break;
        }
        case Go:
            search(action.second);
            break;
        default:
            break;
        }
    }

    void search(qint64 which)
    {
        using Wanted = SearchStep::Action;
        static const QHash<qint64, Wanted> actions{
            {1723, Wanted::FindNext}, {1721, Wanted::FindPrevious}, {1608, Wanted::Replace}, {1609, Wanted::ReplaceAll}, {1614, Wanted::Count},
            {1615, Wanted::MarkAll}, {1633, Wanted::ClearMarks}, {1641, Wanted::FindAll}, {1636, Wanted::FindAllInAll}, {1635, Wanted::ReplaceInAll},
            {1656, Wanted::FindInFiles}, {1660, Wanted::ReplaceInFiles},
        };
        constexpr int inChosenDirection = 1;
        if (which == inChosenDirection) {
            m_result.steps.append(MacroStep::ofSearch({m_search.isBackward ? Wanted::FindPrevious : Wanted::FindNext, m_search}));
        } else if (const auto found = actions.constFind(which); found != actions.cend()) {
            m_result.steps.append(MacroStep::ofSearch({*found, m_search}));
        } else if (constexpr qint64 findInProjects = 1666, replaceInProjects = 1665; which == findInProjects || which == replaceInProjects) {
            leave(which == findInProjects ? text(QT_TRANSLATE_NOOP("Import", "Find in Projects")) : text(QT_TRANSLATE_NOOP("Import", "Replace in Projects")));
        } else {
            leave(text(QT_TRANSLATE_NOOP("Import", "search command %1")).arg(which));
        }
    }

    const std::function<bool(const QString &id)> &m_isCommand;
    Steps m_result;
    SearchOptions m_search;
    bool m_endsLine = false;  // the last step was the first half of a line ending
};

} // namespace

Steps stepsOf(const QList<Action> &actions, const std::function<bool(const QString &id)> &isCommand)
{
    Reader reader(isCommand);
    for (const Action &action : actions)
        reader.take(action);
    return reader.result();
}

} // namespace added_macros

} // namespace chrono_text
