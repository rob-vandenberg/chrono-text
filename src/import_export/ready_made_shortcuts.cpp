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

#include "import_export/ready_made_shortcuts.h"

#include "import_export/keybinding_keys.h"
#include "keyboard_commands.h"

#include <QHash>

#include <algorithm>
#include <iterator>
#include <vector>

// --- Version ------------------------------------------------------------
// ready_made_shortcuts.cpp 2.0.195

// --- Version history ----------------------------------------------------
// v2.0.195: Whether a file holds the whole set
// v0.2.109: F1 stays with About
// v0.2.105: Reached only by an import
// v0.2.104: Initial release

namespace chrono_text {

namespace ready_made_shortcuts {

namespace {

struct Command {
    const char *name;
    const char *ours;
    const char *keys;  // as keybindings.json writes them, with " | " between two shortcuts
};

// Version 1.149 for Linux.
const std::vector<Command> &table()
{
    static const std::vector<Command> commands{
        {"workbench.action.files.newUntitledFile", "File/New", "ctrl+n"},
        {"workbench.action.files.openFile", "File/Open...", "ctrl+o"},
        {"workbench.action.files.openFolder", "File/Open Folder as Workspace...", "ctrl+k ctrl+o"},
        {"workbench.action.files.save", "File/Save", "ctrl+s"},
        {"workbench.action.files.saveAs", "File/Save As...", "ctrl+shift+s"},
        {"workbench.action.files.saveAll", "File/Save All", ""},
        {"workbench.action.files.saveWithoutFormatting", "File/Save", "ctrl+k s"},
        {"workbench.action.files.revealActiveFileInWindows", "File/Open Containing Folder/File Manager", "ctrl+k r"},
        {"workbench.action.files.copyPathOfActiveFile", "Edit/Copy to Clipboard/Copy Current Full File path", "ctrl+k p"},
        {"copyFilePath", "Edit/Copy to Clipboard/Copy Current Full File path", "ctrl+alt+c | ctrl+k ctrl+alt+c"},
        {"workbench.action.closeActiveEditor", "File/Close", "ctrl+w"},
        {"workbench.action.closeAllEditors", "File/Close All", "ctrl+k ctrl+w"},
        {"workbench.action.closeUnmodifiedEditors", "File/Close Multiple Documents/Close All Unchanged", "ctrl+k u"},
        {"workbench.action.closeOtherEditors", "File/Close Multiple Documents/Close All but Active Document", ""},
        {"workbench.action.closeEditorsToTheRight", "File/Close Multiple Documents/Close All to the Right", ""},
        {"workbench.action.reopenClosedEditor", "File/Restore Recent Closed File", "ctrl+shift+t"},
        {"workbench.action.closeWindow", "File/Exit", "ctrl+shift+w | alt+f4"},
        {"workbench.action.quit", "File/Exit", "ctrl+q"},
        {"undo", "Edit/Undo", "ctrl+z"},
        {"redo", "Edit/Redo", "ctrl+shift+z | ctrl+y"},
        {"editor.action.clipboardCutAction", "Edit/Cut", "ctrl+x"},
        {"editor.action.clipboardCopyAction", "Edit/Copy", "ctrl+c"},
        {"editor.action.clipboardPasteAction", "Edit/Paste", "shift+insert | ctrl+v"},
        {"editor.action.selectAll", "Edit/Select All", "ctrl+a"},
        {"deleteRight", "Edit/Delete", "delete"},
        {"editor.action.indentLines", "Edit/Indent/Increase Line Indent", "ctrl+]"},
        {"editor.action.outdentLines", "Edit/Indent/Decrease Line Indent", "ctrl+["},
        {"editor.action.transformToUppercase", "Edit/Convert Case to/UPPERCASE", ""},
        {"editor.action.transformToLowercase", "Edit/Convert Case to/lowercase", ""},
        {"editor.action.transformToTitlecase", "Edit/Convert Case to/Proper Case", ""},
        {"editor.action.copyLinesDownAction", "Edit/Line Operations/Duplicate Current Line", "ctrl+shift+alt+down"},
        {"editor.action.moveLinesUpAction", "Edit/Line Operations/Move Up Current Line", "alt+up"},
        {"editor.action.moveLinesDownAction", "Edit/Line Operations/Move Down Current Line", "alt+down"},
        {"editor.action.joinLines", "Edit/Line Operations/Join Lines", ""},
        {"editor.action.insertLineBefore", "Edit/Line Operations/Insert Blank Line Above Current", "ctrl+shift+enter"},
        {"editor.action.insertLineAfter", "Edit/Line Operations/Insert Blank Line Below Current", "ctrl+enter"},
        {"editor.action.sortLinesAscending", "Edit/Line Operations/Sort Lines Lexicographically Ascending", ""},
        {"editor.action.sortLinesDescending", "Edit/Line Operations/Sort Lines Lexicographically Descending", ""},
        {"editor.action.removeDuplicateLines", "Edit/Line Operations/Remove Duplicate Lines", ""},
        {"editor.action.commentLine", "Edit/Comment/Uncomment/Toggle Single Line Comment", "ctrl+/"},
        {"editor.action.addCommentLine", "Edit/Comment/Uncomment/Single Line Comment", "ctrl+k ctrl+c"},
        {"editor.action.removeCommentLine", "Edit/Comment/Uncomment/Single Line Uncomment", "ctrl+k ctrl+u"},
        {"editor.action.blockComment", "Edit/Comment/Uncomment/Block Comment", "ctrl+shift+a"},
        {"editor.action.triggerSuggest", "Edit/Auto-Completion/Function Completion", "ctrl+i | ctrl+space"},
        {"editor.action.triggerParameterHints", "Edit/Auto-Completion/Function Parameters Hint", "ctrl+shift+space"},
        {"editor.action.trimTrailingWhitespace", "Edit/Blank Operations/Trim Trailing Space", "ctrl+k ctrl+x"},
        {"editor.action.addSelectionToNextFindMatch", "Edit/Multi-select Next/Match Case Only", "ctrl+d"},
        {"editor.action.moveSelectionToNextFindMatch", "Edit/Skip Current & Go to Next Multi-select", "ctrl+k ctrl+d"},
        {"editor.action.selectHighlights", "Edit/Multi-select All/Match Case Only", "ctrl+shift+l"},
        {"editor.action.changeAll", "Edit/Multi-select All/Match Case & Whole Word", "ctrl+f2"},
        {"cursorUndo", "Edit/Undo the Latest Added Multi-Select", "ctrl+u"},
        {"actions.find", "Search/Find...", "ctrl+f"},
        {"workbench.action.findInFiles", "Search/Find in Files...", "ctrl+shift+f"},
        {"workbench.action.replaceInFiles", "Search/Find in Files...", "ctrl+shift+h"},
        {"editor.action.startFindReplaceAction", "Search/Replace...", "ctrl+h"},
        {"editor.action.nextMatchFindAction", "Search/Find Next", "f3"},
        {"editor.action.previousMatchFindAction", "Search/Find Previous", "shift+f3"},
        {"editor.action.nextSelectionMatchFindAction", "Search/Select and Find Next", "ctrl+f3"},
        {"editor.action.previousSelectionMatchFindAction", "Search/Select and Find Previous", "ctrl+shift+f3"},
        {"search.action.focusNextSearchResult", "Search/Next Search Result", "f4"},
        {"search.action.focusPreviousSearchResult", "Search/Previous Search Result", "shift+f4"},
        {"workbench.action.gotoLine", "Search/Go to...", "ctrl+g"},
        {"editor.action.jumpToBracket", "Search/Go to Matching Brace", "ctrl+shift+\\"},
        {"editor.action.selectToBracket", "Search/Select All In-between {} [] or ()", ""},
        {"editor.action.dirtydiff.next", "Search/Change History/Go to Next Change", "alt+f3"},
        {"editor.action.dirtydiff.previous", "Search/Change History/Go to Previous Change", "shift+alt+f3"},
        {"workbench.action.toggleFullScreen", "View/Toggle Full Screen Mode", "f11"},
        {"workbench.action.toggleZenMode", "View/Distraction Free Mode", "ctrl+k z"},
        {"editor.action.toggleWordWrap", "View/Word wrap", "alt+z"},
        {"workbench.action.zoomIn", "View/Zoom/Zoom In (Ctrl+Mouse Wheel Up)", "ctrl+numpad_add | ctrl+shift+= | ctrl+="},
        {"workbench.action.zoomOut", "View/Zoom/Zoom Out (Ctrl+Mouse Wheel Down)", "ctrl+numpad_subtract | ctrl+-"},
        {"workbench.action.zoomReset", "View/Zoom/Restore Default Zoom", "ctrl+numpad0"},
        {"workbench.action.splitEditor", "View/Move/Clone Current Document/Clone to Other View", "ctrl+\\"},
        {"workbench.action.moveEditorToNextGroup", "View/Move/Clone Current Document/Move to Other View", "ctrl+alt+right"},
        {"workbench.action.focusRightGroup", "View/Focus on Another View", "ctrl+k ctrl+right"},
        {"workbench.action.nextEditor", "View/Tab/Next Tab", "ctrl+pagedown"},
        {"workbench.action.previousEditor", "View/Tab/Previous Tab", "ctrl+pageup"},
        {"workbench.action.moveEditorLeftInGroup", "View/Tab/Move Tab Backward", "ctrl+shift+pageup"},
        {"workbench.action.moveEditorRightInGroup", "View/Tab/Move Tab Forward", "ctrl+shift+pagedown"},
        {"workbench.action.lastEditorInGroup", "View/Tab/Last Tab", "ctrl+9 | alt+0"},
        {"editor.foldAll", "View/Fold All", "ctrl+k ctrl+0"},
        {"editor.unfoldAll", "View/Unfold All", "ctrl+k ctrl+j"},
        {"editor.fold", "View/Fold Current Level", "ctrl+shift+["},
        {"editor.unfold", "View/Unfold Current Level", "ctrl+shift+]"},
        {"workbench.action.gotoSymbol", "View/Function List", "ctrl+shift+o"},
        {"workbench.view.explorer", "View/Folder as Workspace", "ctrl+shift+e"},
        {"workbench.action.openSettings", "Settings/Preferences...", "ctrl+,"},
        {"workbench.action.openGlobalKeybindings", "Settings/Keyboard Shortcuts...", "ctrl+k ctrl+s"},
        {"workbench.action.selectTheme", "Settings/Theme Editor...", "ctrl+k ctrl+t"},
        {"workbench.action.openEditorAtIndex1", "View/Tab/1st Tab", "alt+1"},
        {"workbench.action.openEditorAtIndex2", "View/Tab/2nd Tab", "alt+2"},
        {"workbench.action.openEditorAtIndex3", "View/Tab/3rd Tab", "alt+3"},
        {"workbench.action.openEditorAtIndex4", "View/Tab/4th Tab", "alt+4"},
        {"workbench.action.openEditorAtIndex5", "View/Tab/5th Tab", "alt+5"},
        {"workbench.action.openEditorAtIndex6", "View/Tab/6th Tab", "alt+6"},
        {"workbench.action.openEditorAtIndex7", "View/Tab/7th Tab", "alt+7"},
        {"workbench.action.openEditorAtIndex8", "View/Tab/8th Tab", "alt+8"},
        {"workbench.action.openEditorAtIndex9", "View/Tab/9th Tab", "alt+9"},
        {"editor.foldLevel1", "View/Fold Level/1", "ctrl+k ctrl+1"},
        {"editor.foldLevel2", "View/Fold Level/2", "ctrl+k ctrl+2"},
        {"editor.foldLevel3", "View/Fold Level/3", "ctrl+k ctrl+3"},
        {"editor.foldLevel4", "View/Fold Level/4", "ctrl+k ctrl+4"},
        {"editor.foldLevel5", "View/Fold Level/5", "ctrl+k ctrl+5"},
        {"editor.foldLevel6", "View/Fold Level/6", "ctrl+k ctrl+6"},
        {"editor.foldLevel7", "View/Fold Level/7", "ctrl+k ctrl+7"},
        {"tab", "Text area/TAB", "tab"},
        {"outdent", "Text area/BACKTAB", "shift+tab"},
        {"editor.action.toggleOvertypeInsertMode", "Text area/EDITTOGGLEOVERTYPE", "insert"},
        {"deleteLeft", "Text area/DELETEBACK", "shift+backspace | backspace"},
        {"deleteWordLeft", "Text area/DELWORDLEFT", "ctrl+backspace"},
        {"deleteWordRight", "Text area/DELWORDRIGHT", "ctrl+delete"},
        {"deleteAllLeft", "Text area/DELLINELEFT", ""},
        {"deleteAllRight", "Text area/DELLINERIGHT", ""},
        {"editor.action.deleteLines", "Text area/LINEDELETE", "ctrl+shift+k"},
        {"cursorDown", "Text area/LINEDOWN", "down"},
        {"cursorDownSelect", "Text area/LINEDOWNEXTEND", "shift+down"},
        {"cursorUp", "Text area/LINEUP", "up"},
        {"cursorUpSelect", "Text area/LINEUPEXTEND", "shift+up"},
        {"cursorLeft", "Text area/CHARLEFT", "left"},
        {"cursorLeftSelect", "Text area/CHARLEFTEXTEND", "shift+left"},
        {"cursorRight", "Text area/CHARRIGHT", "right"},
        {"cursorRightSelect", "Text area/CHARRIGHTEXTEND", "shift+right"},
        {"scrollLineDown", "Text area/LINESCROLLDOWN", "ctrl+down"},
        {"scrollLineUp", "Text area/LINESCROLLUP", "ctrl+up"},
        {"cursorWordLeft", "Text area/WORDLEFT", "ctrl+left"},
        {"cursorWordLeftSelect", "Text area/WORDLEFTEXTEND", "ctrl+shift+left"},
        {"cursorWordEndRight", "Text area/WORDRIGHT", "ctrl+right"},
        {"cursorWordEndRightSelect", "Text area/WORDRIGHTENDEXTEND", "ctrl+shift+right"},
        {"cursorHome", "Text area/VCHOMEWRAP", "home"},
        {"cursorHomeSelect", "Text area/VCHOMEWRAPEXTEND", "shift+home"},
        {"cursorEnd", "Text area/LINEENDWRAP", "end"},
        {"cursorEndSelect", "Text area/LINEENDWRAPEXTEND", "shift+end"},
        {"cursorTop", "Text area/DOCUMENTSTART", "ctrl+home"},
        {"cursorTopSelect", "Text area/DOCUMENTSTARTEXTEND", "ctrl+shift+home"},
        {"cursorBottom", "Text area/DOCUMENTEND", "ctrl+end"},
        {"cursorBottomSelect", "Text area/DOCUMENTENDEXTEND", "ctrl+shift+end"},
        {"cursorPageUp", "Text area/PAGEUP", "pageup"},
        {"cursorPageUpSelect", "Text area/PAGEUPEXTEND", "shift+pageup"},
        {"cursorPageDown", "Text area/PAGEDOWN", "pagedown"},
        {"cursorPageDownSelect", "Text area/PAGEDOWNEXTEND", "shift+pagedown"},
    };
    return commands;
}

// The keys that do something there which Chrono Text doesn't have.
const std::vector<const char *> &otherKeys()
{
    static const std::vector<const char *> keys{
        "ctrl+l", "alt+pagedown", "alt+pageup", "ctrl+k ctrl+i", "ctrl+shift+alt+up", "ctrl+shift+.",
        "ctrl+shift+,", "ctrl+shift+up", "shift+alt+up", "shift+alt+i", "ctrl+shift+down", "shift+alt+down", "alt+f8", "f8", "shift+alt+f8",
        "shift+f8", "alt+f9", "shift+alt+f9", "ctrl+alt+backspace", "ctrl+k ctrl+b", "shift+f10", "shift+alt+right", "shift+alt+left",
        "ctrl+m", "alt+c", "alt+l", "alt+r", "alt+w", "alt+p", "ctrl+k ctrl+shift+alt+c", "alt+f2", "shift+alt+f2", "shift+f9",
        "ctrl+k ctrl+shift+n", "ctrl+; ctrl+x", "ctrl+; ctrl+shift+a", "ctrl+; ctrl+shift+c", "ctrl+; ctrl+shift+f", "ctrl+; ctrl+shift+l",
        "ctrl+; ctrl+a", "ctrl+; ctrl+c", "ctrl+; ctrl+f", "ctrl+; ctrl+e", "ctrl+; ctrl+l", "ctrl+; ctrl+m", "ctrl+; e", "ctrl+; l",
        "ctrl+; a", "ctrl+; c", "ctrl+; f", "ctrl+; ctrl+shift+i", "ctrl+; ctrl+i", "ctrl+alt+/", "ctrl+k ctrl+shift+w", "ctrl+k w",
        "ctrl+k ctrl+up", "ctrl+k ctrl+down", "ctrl+8", "ctrl+5", "ctrl+1", "ctrl+4", "ctrl+k ctrl+left", "f6", "shift+f6", "ctrl+2",
        "ctrl+7", "ctrl+0", "ctrl+6", "ctrl+3", "ctrl+k enter", "ctrl+k ctrl+r", "ctrl+k down", "ctrl+k left", "ctrl+k right", "ctrl+k up",
        "shift+alt+1", "shift+alt+9", "ctrl+alt+left", "ctrl+k ctrl+q", "ctrl+shift+n", "ctrl+k ctrl+pagedown", "ctrl+r",
        "ctrl+k ctrl+pageup", "ctrl+e", "ctrl+p", "ctrl+alt+o", "ctrl+k ctrl+p", "ctrl+t", "ctrl+shift+p", "ctrl+k ctrl+\\",
        "ctrl+alt+b", "shift+alt+0", "ctrl+j", "ctrl+k d", "shift+alt+f4",
        "ctrl+b", "ctrl+shift+b", "ctrl+shift+x", "ctrl+alt+i", "f2", "f7", "f12",
    };
    return keys;
}

struct Set {
    CShortcutProgram::Keys keys;  // of our commands that have keys there
    QList<QKeySequence> all;      // also those that do nothing here
};

const Set &set()
{
    static const Set made = [] {
        Set one;
        for (const Command &command : table()) {
            for (const QString &text : QString::fromLatin1(command.keys).split(QStringLiteral(" | "), Qt::SkipEmptyParts)) {
                const QKeySequence key = keybinding_keys::read(text).keys;
                one.keys[QString::fromLatin1(command.ours)].append(key);
                one.all.append(key);
            }
        }
        for (const char *text : otherKeys())
            one.all.append(keybinding_keys::read(QString::fromLatin1(text)).keys);
        return one;
    }();
    return made;
}

// Of the main window: the keys of a command that works only in the settings windows are never in the way.
bool isInMainWindow(const KeyboardCommands &commands, const QString &id)
{
    return !commands.mayShareKey(id, QStringLiteral("File/New"));
}

} // namespace

bool isUsed(const KeyboardCommands &commands, const QKeySequence &key)
{
    return std::any_of(set().all.cbegin(), set().all.cend(), [&](const QKeySequence &each) { return commands.isInTheWay(each, key); });
}

CShortcutProgram::Keys keys(const KeyboardCommands &commands)
{
    CShortcutProgram::Keys result;
    for (const CShortcutProgram::Action &action : commands.actions()) {
        QList<QKeySequence> now = commands.keys(action.id);
        if (const auto found = set().keys.constFind(action.id); found != set().keys.cend()) {
            QList<QKeySequence> given = *found;
            given.removeIf([&](const QKeySequence &key) { return commands.isReserved(action.id, key); });
            // The menu shows the first: one that the command has already, so that it stays what the user knows.
            const auto placeOf = [&](const QKeySequence &key) {
                const auto isKey = [&](const QKeySequence &each) { return commands.isSameKey(each, key); };
                return std::distance(now.cbegin(), std::find_if(now.cbegin(), now.cend(), isKey));
            };
            std::stable_sort(given.begin(), given.end(), [&](const QKeySequence &a, const QKeySequence &b) { return placeOf(a) < placeOf(b); });
            now = given;
        } else if (isInMainWindow(commands, action.id)) {
            now.removeIf([&commands](const QKeySequence &key) {
                return isUsed(commands, key);
            });
        }
        result.insert(action.id, now);
    }
    return result;
}

bool isInUse(const KeyboardCommands &commands)
{
    const CShortcutProgram::Keys all = keys(commands);
    return std::all_of(all.keyBegin(), all.keyEnd(), [&](const QString &id) { return all.value(id) == commands.keys(id); });
}

QString commandOf(const QString &name)
{
    static const QHash<QString, QString> all = [] {
        QHash<QString, QString> ours;
        for (const Command &command : table())
            ours.insert(QString::fromLatin1(command.name), QString::fromLatin1(command.ours));
        return ours;
    }();
    return all.value(name);
}

bool areAllIn(const QHash<QString, QList<QKeySequence>> &keys)
{
    return std::all_of(table().cbegin(), table().cend(), [&keys](const Command &command) {
        const QStringList own = QString::fromLatin1(command.keys).split(QStringLiteral(" | "), Qt::SkipEmptyParts);
        const QList<QKeySequence> given = keys.value(QString::fromLatin1(command.name));
        return std::all_of(own.cbegin(), own.cend(), [&given](const QString &text) { return given.contains(keybinding_keys::read(text).keys); });
    });
}
} // namespace ready_made_shortcuts

} // namespace chrono_text
