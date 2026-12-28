# What differs between the three sets of shortcuts

The three files in this folder come with the program, in its folder `keyboard-shortcuts`, and Import... in Keyboard Shortcuts offers them:

1. `chrono-text.json`: the default keys of Chrono Text, 193 commands. It is an export file of Chrono Text.
2. `vs-code.json`: the default keys of VS Code for the commands that both programs have, 123 commands. It is a list of keybindings, as VS Code writes them.
3. `reference-program.xml`: the default keys of the reference program for the commands that both programs have, 176 commands. It has the format of that program. Its name beside the program is that of the program itself.

A command that isn't in a file keeps the keys it has, unless the file needs one of them for another command. The custom texts and macros are in none of the files.
Two keys of VS Code are left out on purpose: F1 stays with About, and `Ctrl+Alt+-` with User-interface scaling, Smaller. With this set `Ctrl+Alt+C` copies the path of the file, so View > Compare > Compare has no key.

## Chrono Text and the reference program

Everything that differs, 18 commands. The text area has the same keys in both.

| Command | Chrono Text | VS Code | Reference program |
|---|---|---|---|
| Search > Mark... | `Ctrl+M then Ctrl+M` | (not in the file) | `Ctrl+M` |
| Next section | `PgDown` | (not in the file) | (not in the file) |
| Previous section | `PgUp` | (not in the file) | (not in the file) |
| Search settings | `F3` or `Ctrl+F` | (not in the file) | (not in the file) |
| Settings > Preferences... | `Ctrl+,` | `Ctrl+,` | (not in the file) |
| View > Compare > Clear Active Compare | `Ctrl+Alt+X` | (not in the file) | (not in the file) |
| View > Compare > Clear All Compares | `Ctrl+Alt+Shift+X` | (not in the file) | (not in the file) |
| View > Compare > Compare | `Ctrl+Alt+C` | (not in the file) | (not in the file) |
| View > Compare > First | `Ctrl+Alt+PgUp` | (not in the file) | (not in the file) |
| View > Compare > Git Diff | `Ctrl+Alt+G` | (not in the file) | (not in the file) |
| View > Compare > Last | `Ctrl+Alt+PgDown` | (not in the file) | (not in the file) |
| View > Compare > Next | `Alt+PgDown` | (not in the file) | (not in the file) |
| View > Compare > Previous | `Alt+PgUp` | (not in the file) | (not in the file) |
| View > Compare > SVN Diff | `Ctrl+Alt+V` | (not in the file) | (not in the file) |
| View > Compare > Set as First to Compare | `Ctrl+Alt+1` | (not in the file) | (not in the file) |
| Back to 100% | `Ctrl+Alt+0` | (not in the file) | (not in the file) |
| Larger | `Ctrl+Alt++` or `Ctrl+Alt+=` | (not in the file) | (not in the file) |
| Smaller | `Ctrl+Alt+-` | (not in the file) | (not in the file) |

## Chrono Text and VS Code: other keys

43 commands have keys in both, but not the same.

| Command | Chrono Text | VS Code | Reference program |
|---|---|---|---|
| Edit > Auto-Completion > Function Completion | `Ctrl+Space` | `Ctrl+Space` or `Ctrl+I` | `Ctrl+Space` |
| Edit > Comment/Uncomment > Block Comment | `Ctrl+Shift+Q` | `Ctrl+Shift+A` | `Ctrl+Shift+Q` |
| Edit > Comment/Uncomment > Single Line Comment | `Ctrl+K` | `Ctrl+K then Ctrl+C` | `Ctrl+K` |
| Edit > Comment/Uncomment > Single Line Uncomment | `Ctrl+Shift+K` | `Ctrl+K then Ctrl+U` | `Ctrl+Shift+K` |
| Edit > Comment/Uncomment > Toggle Single Line Comment | `Ctrl+Q` | `Ctrl+/` | `Ctrl+Q` |
| Edit > Copy | `Ctrl+C` or `Ctrl+Ins` | `Ctrl+C` | `Ctrl+C` or `Ctrl+Ins` |
| Edit > Cut | `Ctrl+X` or `Shift+Del` | `Ctrl+X` | `Ctrl+X` or `Shift+Del` |
| Edit > Line Operations > Insert Blank Line Above Current | `Ctrl+Alt+Return` | `Ctrl+Shift+Return` | `Ctrl+Alt+Return` |
| Edit > Line Operations > Insert Blank Line Below Current | `Ctrl+Alt+Shift+Return` | `Ctrl+Return` | `Ctrl+Alt+Shift+Return` |
| Edit > Line Operations > Move Down Current Line | `Ctrl+Shift+Down` | `Alt+Down` | `Ctrl+Shift+Down` |
| Edit > Line Operations > Move Up Current Line | `Ctrl+Shift+Up` | `Alt+Up` | `Ctrl+Shift+Up` |
| Edit > Undo | `Ctrl+Z` or `Alt+Backspace` | `Ctrl+Z` | `Ctrl+Z` or `Alt+Backspace` |
| File > Close All | `Ctrl+Shift+W` | `Ctrl+K then Ctrl+W` | `Ctrl+Shift+W` |
| File > Exit | `Alt+F4` | `Alt+F4` or `Ctrl+Shift+W` or `Ctrl+Q` | `Alt+F4` |
| File > Save | `Ctrl+S` | `Ctrl+S` or `Ctrl+K then S` | `Ctrl+S` |
| File > Save As... | `Ctrl+Alt+S` | `Ctrl+Shift+S` | `Ctrl+Alt+S` |
| Search > Find in Files... | `Ctrl+Shift+F` | `Ctrl+Shift+F` or `Ctrl+Shift+H` | `Ctrl+Shift+F` |
| Search > Go to Matching Brace | `Ctrl+B` | `Ctrl+Shift+\` | `Ctrl+B` |
| Delete the line | `Ctrl+Shift+L` | `Ctrl+Shift+K` | `Ctrl+Shift+L` |
| View > Focus on Another View | `F8` | `Ctrl+K then Ctrl+Right` | `F8` |
| View > Fold All | `Alt+0` | `Ctrl+K then Ctrl+0` | `Alt+0` |
| View > Fold Current Level | `Ctrl+Alt+F` | `Ctrl+Shift+[` | `Ctrl+Alt+F` |
| View > Fold Level > 1 | `Alt+1` | `Ctrl+K then Ctrl+1` | `Alt+1` |
| View > Fold Level > 2 | `Alt+2` | `Ctrl+K then Ctrl+2` | `Alt+2` |
| View > Fold Level > 3 | `Alt+3` | `Ctrl+K then Ctrl+3` | `Alt+3` |
| View > Fold Level > 4 | `Alt+4` | `Ctrl+K then Ctrl+4` | `Alt+4` |
| View > Fold Level > 5 | `Alt+5` | `Ctrl+K then Ctrl+5` | `Alt+5` |
| View > Fold Level > 6 | `Alt+6` | `Ctrl+K then Ctrl+6` | `Alt+6` |
| View > Fold Level > 7 | `Alt+7` | `Ctrl+K then Ctrl+7` | `Alt+7` |
| View > Tab > 1st Tab | `Ctrl+Num+1` | `Alt+1` | `Ctrl+Num+1` |
| View > Tab > 2nd Tab | `Ctrl+Num+2` | `Alt+2` | `Ctrl+Num+2` |
| View > Tab > 3rd Tab | `Ctrl+Num+3` | `Alt+3` | `Ctrl+Num+3` |
| View > Tab > 4th Tab | `Ctrl+Num+4` | `Alt+4` | `Ctrl+Num+4` |
| View > Tab > 5th Tab | `Ctrl+Num+5` | `Alt+5` | `Ctrl+Num+5` |
| View > Tab > 6th Tab | `Ctrl+Num+6` | `Alt+6` | `Ctrl+Num+6` |
| View > Tab > 7th Tab | `Ctrl+Num+7` | `Alt+7` | `Ctrl+Num+7` |
| View > Tab > 8th Tab | `Ctrl+Num+8` | `Alt+8` | `Ctrl+Num+8` |
| View > Tab > 9th Tab | `Ctrl+Num+9` | `Alt+9` | `Ctrl+Num+9` |
| View > Unfold All | `Alt+Shift+0` | `Ctrl+K then Ctrl+J` | `Alt+Shift+0` |
| View > Unfold Current Level | `Ctrl+Alt+Shift+F` | `Ctrl+Shift+]` | `Ctrl+Alt+Shift+F` |
| View > Zoom > Restore Default Zoom | `Ctrl+Num+/` | `Ctrl+Num+0` | `Ctrl+Num+/` |
| View > Zoom > Zoom In (Ctrl+Mouse Wheel Up) | `Ctrl+Num++` | `Ctrl+Num++` or `Ctrl+Shift+=` or `Ctrl+=` | `Ctrl+Num++` |
| View > Zoom > Zoom Out (Ctrl+Mouse Wheel Down) | `Ctrl+Num+-` | `Ctrl+Num+-` or `Ctrl+-` | `Ctrl+Num+-` |

## Only VS Code has a key

24 commands.

| Command | Chrono Text | VS Code | Reference program |
|---|---|---|---|
| Edit > Blank Operations > Trim Trailing Space | (not in the file) | `Ctrl+K then Ctrl+X` | (not in the file) |
| Edit > Copy to Clipboard > Copy Current Full File path | (not in the file) | `Ctrl+K then P` or `Ctrl+Alt+C` or `Ctrl+K then Ctrl+Alt+C` | (not in the file) |
| Edit > Indent > Decrease Line Indent | (not in the file) | `Ctrl+[` | (not in the file) |
| Edit > Indent > Increase Line Indent | (not in the file) | `Ctrl+]` | (not in the file) |
| Edit > Line Operations > Duplicate Current Line | (not in the file) | `Ctrl+Alt+Shift+Down` | (not in the file) |
| Edit > Multi-select All > Match Case & Whole Word | (not in the file) | `Ctrl+F2` | (not in the file) |
| Edit > Multi-select All > Match Case Only | (not in the file) | `Ctrl+Shift+L` | (not in the file) |
| Edit > Multi-select Next > Match Case Only | (not in the file) | `Ctrl+D` | (not in the file) |
| Edit > Skip Current & Go to Next Multi-select | (not in the file) | `Ctrl+K then Ctrl+D` | (not in the file) |
| Edit > Undo the Latest Added Multi-Select | (not in the file) | `Ctrl+U` | (not in the file) |
| File > Close Multiple Documents > Close All Unchanged | (not in the file) | `Ctrl+K then U` | (not in the file) |
| File > Open Containing Folder > File Manager | (not in the file) | `Ctrl+K then R` | (not in the file) |
| File > Open Folder as Workspace... | (not in the file) | `Ctrl+K then Ctrl+O` | (not in the file) |
| Search > Change History > Go to Next Change | (not in the file) | `Alt+F3` | (not in the file) |
| Search > Change History > Go to Previous Change | (not in the file) | `Alt+Shift+F3` | (not in the file) |
| Settings > Keyboard Shortcuts... | (not in the file) | `Ctrl+K then Ctrl+S` | (not in the file) |
| Settings > Theme Editor... | (not in the file) | `Ctrl+K then Ctrl+T` | (not in the file) |
| View > Distraction Free Mode | (not in the file) | `Ctrl+K then Z` | (not in the file) |
| View > Folder as Workspace | (not in the file) | `Ctrl+Shift+E` | (not in the file) |
| View > Function List | (not in the file) | `Ctrl+Shift+O` | (not in the file) |
| View > Move/Clone Current Document > Clone to Other View | (not in the file) | `Ctrl+\` | (not in the file) |
| View > Move/Clone Current Document > Move to Other View | (not in the file) | `Ctrl+Alt+Right` | (not in the file) |
| View > Tab > Last Tab | (not in the file) | `Ctrl+9` or `Alt+0` | (not in the file) |
| View > Word wrap | (not in the file) | `Alt+Z` | (not in the file) |

## Not in the set of VS Code

94 commands of our own set.

| Command | Chrono Text | VS Code | Reference program |
|---|---|---|---|
| Help > About | `F1` | (not in the file) | `F1` |
| Edit > Auto-Completion > Function Parameters Next Hint | `Alt+Down` | (not in the file) | `Alt+Down` |
| Edit > Auto-Completion > Function Parameters Previous Hint | `Alt+Up` | (not in the file) | `Alt+Up` |
| Edit > Auto-Completion > Path Completion | `Ctrl+Alt+Space` | (not in the file) | `Ctrl+Alt+Space` |
| Edit > Auto-Completion > Word Completion | `Ctrl+Return` | (not in the file) | `Ctrl+Return` |
| Edit > Begin/End Select | `Ctrl+Shift+B` | (not in the file) | `Ctrl+Shift+B` |
| Edit > Begin/End Select in Column Mode | `Alt+Shift+B` | (not in the file) | `Alt+Shift+B` |
| Edit > Column Editor... | `Alt+C` | (not in the file) | `Alt+C` |
| Edit > Convert Case to > Proper Case | `Alt+U` | (not in the file) | `Alt+U` |
| Edit > Convert Case to > Proper Case (blend) | `Alt+Shift+U` | (not in the file) | `Alt+Shift+U` |
| Edit > Convert Case to > Sentence case | `Ctrl+Alt+U` | (not in the file) | `Ctrl+Alt+U` |
| Edit > Convert Case to > Sentence case (blend) | `Ctrl+Alt+Shift+U` | (not in the file) | `Ctrl+Alt+Shift+U` |
| Edit > Convert Case to > UPPERCASE | `Ctrl+Shift+U` | (not in the file) | `Ctrl+Shift+U` |
| Edit > Convert Case to > lowercase | `Ctrl+U` | (not in the file) | `Ctrl+U` |
| Edit > Line Operations > Join Lines | `Ctrl+J` | (not in the file) | `Ctrl+J` |
| Edit > Line Operations > Split Lines | `Ctrl+I` | (not in the file) | `Ctrl+I` |
| File > Print... | `Ctrl+P` | (not in the file) | `Ctrl+P` |
| File > Reload from Disk | `Ctrl+R` | (not in the file) | `Ctrl+R` |
| File > Save All | `Ctrl+Shift+S` | (not in the file) | `Ctrl+Shift+S` |
| Macro > Playback | `Ctrl+Shift+P` | (not in the file) | `Ctrl+Shift+P` |
| Macro > Start or Stop Recording | `Ctrl+Shift+R` | (not in the file) | `Ctrl+Shift+R` |
| Search > Bookmark > Next Bookmark | `F2` | (not in the file) | `F2` |
| Search > Bookmark > Previous Bookmark | `Shift+F2` | (not in the file) | `Shift+F2` |
| Search > Bookmark > Toggle Bookmark | `Ctrl+F2` | (not in the file) | `Ctrl+F2` |
| Search > Find (Volatile) Next | `Ctrl+Alt+F3` | (not in the file) | `Ctrl+Alt+F3` |
| Search > Find (Volatile) Previous | `Ctrl+Alt+Shift+F3` | (not in the file) | `Ctrl+Alt+Shift+F3` |
| Search > Incremental Search | `Ctrl+Alt+I` | (not in the file) | `Ctrl+Alt+I` |
| Search > Jump Down > Color 1 | `Ctrl+1` | (not in the file) | `Ctrl+1` |
| Search > Jump Down > Color 2 | `Ctrl+2` | (not in the file) | `Ctrl+2` |
| Search > Jump Down > Color 3 | `Ctrl+3` | (not in the file) | `Ctrl+3` |
| Search > Jump Down > Color 4 | `Ctrl+4` | (not in the file) | `Ctrl+4` |
| Search > Jump Down > Color 5 | `Ctrl+5` | (not in the file) | `Ctrl+5` |
| Search > Jump Down > Find Mark | `Ctrl+0` | (not in the file) | `Ctrl+0` |
| Search > Jump Up > Color 1 | `Ctrl+Shift+1` | (not in the file) | `Ctrl+Shift+1` |
| Search > Jump Up > Color 2 | `Ctrl+Shift+2` | (not in the file) | `Ctrl+Shift+2` |
| Search > Jump Up > Color 3 | `Ctrl+Shift+3` | (not in the file) | `Ctrl+Shift+3` |
| Search > Jump Up > Color 4 | `Ctrl+Shift+4` | (not in the file) | `Ctrl+Shift+4` |
| Search > Jump Up > Color 5 | `Ctrl+Shift+5` | (not in the file) | `Ctrl+Shift+5` |
| Search > Jump Up > Find Mark | `Ctrl+Shift+0` | (not in the file) | `Ctrl+Shift+0` |
| Search > Mark... | `Ctrl+M then Ctrl+M` | (not in the file) | `Ctrl+M` |
| Search > Search Results Window | `F7` | (not in the file) | `F7` |
| Search > Select All In-between {} [] or () | `Ctrl+Alt+B` | (not in the file) | `Ctrl+Alt+B` |
| Next section | `PgDown` | (not in the file) | (not in the file) |
| Previous section | `PgUp` | (not in the file) | (not in the file) |
| Search settings | `F3` or `Ctrl+F` | (not in the file) | (not in the file) |
| Select a column one character left | `Alt+Shift+Left` | (not in the file) | `Alt+Shift+Left` |
| Select a column one character right | `Alt+Shift+Right` | (not in the file) | `Alt+Shift+Right` |
| Delete to the start of the line | `Ctrl+Shift+Backspace` | (not in the file) | `Ctrl+Shift+Backspace` |
| Delete to the end of the line | `Ctrl+Shift+Del` | (not in the file) | `Ctrl+Shift+Del` |
| Move to the start of the line on the screen | `Alt+Home` | (not in the file) | `Alt+Home` |
| Copy the line | `Ctrl+Shift+X` | (not in the file) | `Ctrl+Shift+X` |
| Cut the line | `Ctrl+L` | (not in the file) | `Ctrl+L` |
| Select a column one line down | `Alt+Shift+Down` | (not in the file) | `Alt+Shift+Down` |
| Move to the end of the line on the screen | `Alt+End` | (not in the file) | `Alt+End` |
| Select a column to the end of the line | `Alt+Shift+End` | (not in the file) | `Alt+Shift+End` |
| Swap the line with the one above | `Ctrl+T` | (not in the file) | `Ctrl+T` |
| Select a column one line up | `Alt+Shift+Up` | (not in the file) | `Alt+Shift+Up` |
| New line | `Return` or `Shift+Return` | (not in the file) | `Return` or `Shift+Return` |
| Select a column one page down | `Alt+Shift+PgDown` | (not in the file) | `Alt+Shift+PgDown` |
| Select a column one page up | `Alt+Shift+PgUp` | (not in the file) | `Alt+Shift+PgUp` |
| Move to the next paragraph | `Ctrl+]` | (not in the file) | `Ctrl+]` |
| Select to the next paragraph | `Ctrl+Shift+]` | (not in the file) | `Ctrl+Shift+]` |
| Move to the previous paragraph | `Ctrl+[` | (not in the file) | `Ctrl+[` |
| Select to the previous paragraph | `Ctrl+Shift+[` | (not in the file) | `Ctrl+Shift+[` |
| Duplicate the selection or the line | `Ctrl+D` | (not in the file) | `Ctrl+D` |
| Select a column to the start of the line | `Alt+Shift+Home` | (not in the file) | `Alt+Shift+Home` |
| Move one part of a word left | `Ctrl+/` | (not in the file) | `Ctrl+/` |
| Select one part of a word left | `Ctrl+Shift+/` | (not in the file) | `Ctrl+Shift+/` |
| Move one part of a word right | `Ctrl+\` | (not in the file) | `Ctrl+\` |
| Select one part of a word right | `Ctrl+Shift+\` | (not in the file) | `Ctrl+Shift+\` |
| Back to 100% | `Ctrl+Alt+0` | (not in the file) | (not in the file) |
| Larger | `Ctrl+Alt++` or `Ctrl+Alt+=` | (not in the file) | (not in the file) |
| Smaller | `Ctrl+Alt+-` | (not in the file) | (not in the file) |
| View > Compare > Clear Active Compare | `Ctrl+Alt+X` | (not in the file) | (not in the file) |
| View > Compare > Clear All Compares | `Ctrl+Alt+Shift+X` | (not in the file) | (not in the file) |
| View > Compare > Compare | `Ctrl+Alt+C` | (not in the file) | (not in the file) |
| View > Compare > First | `Ctrl+Alt+PgUp` | (not in the file) | (not in the file) |
| View > Compare > Git Diff | `Ctrl+Alt+G` | (not in the file) | (not in the file) |
| View > Compare > Last | `Ctrl+Alt+PgDown` | (not in the file) | (not in the file) |
| View > Compare > Next | `Alt+PgDown` | (not in the file) | (not in the file) |
| View > Compare > Previous | `Alt+PgUp` | (not in the file) | (not in the file) |
| View > Compare > SVN Diff | `Ctrl+Alt+V` | (not in the file) | (not in the file) |
| View > Compare > Set as First to Compare | `Ctrl+Alt+1` | (not in the file) | (not in the file) |
| View > Fold Level > 8 | `Alt+8` | (not in the file) | `Alt+8` |
| View > Hide Lines | `Alt+H` | (not in the file) | `Alt+H` |
| View > Post-It | `F12` | (not in the file) | `F12` |
| View > Unfold Level > 1 | `Alt+Shift+1` | (not in the file) | `Alt+Shift+1` |
| View > Unfold Level > 2 | `Alt+Shift+2` | (not in the file) | `Alt+Shift+2` |
| View > Unfold Level > 3 | `Alt+Shift+3` | (not in the file) | `Alt+Shift+3` |
| View > Unfold Level > 4 | `Alt+Shift+4` | (not in the file) | `Alt+Shift+4` |
| View > Unfold Level > 5 | `Alt+Shift+5` | (not in the file) | `Alt+Shift+5` |
| View > Unfold Level > 6 | `Alt+Shift+6` | (not in the file) | `Alt+Shift+6` |
| View > Unfold Level > 7 | `Alt+Shift+7` | (not in the file) | `Alt+Shift+7` |
| View > Unfold Level > 8 | `Alt+Shift+8` | (not in the file) | `Alt+Shift+8` |
