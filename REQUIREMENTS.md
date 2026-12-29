# Requirements of Chrono Text

What the program must do (G-36). Read first in every chat.

## Purpose

Chrono Text is a text editor for Linux: a cleanroom implementation of the reference program, an established text
and source-code editor for Windows.

1. The reference program's behaviour is the requirement: what it does, shows and offers, Chrono Text does too.
2. Cleanroom: Chrono Text is written from the reference program's behaviour only, never from anybody's source code.
3. Platform: Linux.

## The Chrono requirements

Chrono Text follows the Chrono application requirements, which every Chrono program shares, with these deviations,
all decided by the owner:

1. Settings follow the Chrono requirements completely: Chrono Text has the shared Chrono Preferences window. The
   reference program's own settings dialogs are not copied; only which settings exist and what they do.
2. Two kinds of colours:
   1. The editing area (text, syntax colours, margins, caret, selection and the like) takes its colours from the
      chosen theme: a file of the program's own (item 17). Themes in the reference program's format can be imported and exported.
   2. Everything else (the window, menus, panels, the Preferences window) follows the Chrono palette, with Light, Dark,
      Follow the system, High-contrast light, High-contrast dark and Custom (Theme, fonts and UI scaling, 7).
   3. Every colour of the interface comes from the UI theme, none is written in the program (the owner, 23 December 2026). The colours that only
      Chrono Text has, such as the seven of the toolbar, stand in its own `ui-theme-dark.json`, `ui-theme-light.json`, `ui-theme-high-contrast-light.json` and `ui-theme-high-contrast-dark.json`; a UI theme can give them
      others. The text on paper, and the text itself, have the colours of the editor theme.
3. Fonts: Noto Sans, Noto Sans Mono, Cascadia Code, Cascadia Mono, Source Code Pro and Roboto Mono are shipped, but the editor allows any font, including the font a theme file
   names.
4. The main window's title shows the open file's full path followed by the program name, "/home/user/notes.txt -
   Chrono Text"; with unsaved changes an asterisk goes in front, without a space; a new, unnamed file is "new 1",
   "new 2" and so on.
5. Keyboard shortcuts: no key is ambiguous. Shortcuts imported from a file in the reference program's format are
   checked, and one that would make a key ambiguous is refused.
6. Everything else follows the reference program. Where the two differ and this list does not settle it, the owner
   decides.

## Rules for everything in Chrono Text

1. Every popup opens inside its own window when it fits there (the owner, decision 93): the menus of the menu bar and their
   submenus, the menus of the status bar, of the tabs, of the text and of a button, and every dropdown list, in the main
   window, Preferences, Find, the Column Editor and every dialog, now and later.
   1. With no room below, it opens upwards: a menu at the mouse with its bottom edge at the mouse, a list above its field; a
      submenu moves up as far as needed, and stays beside its row when that row itself sticks out of the window.
   2. With no room on the right, a menu at the mouse opens to the left with its right edge at the mouse, and a submenu on the
      left of its menu. A menu under its word in the menu bar or under its button, and a list wider than its field, have
      their right edges lined up with it.
   3. Both directions are decided apart. A popup that fits in the window in neither way of a direction stays in that direction
      where it would be without this rule, and may stick out.
   4. A popup never falls off the screen: this goes before the rest. This rule never makes it cover the field, word or button it
      belongs to, and opening a popup never chooses an item under the mouse.

## Features

The detailed features are worked out with the owner in brainstorms, and added here one by one.

### The main window

1. The window holds the open documents in tabs below the menu bar, each with its own text area (Scintilla). Text
   can be typed, selected and edited in it. The title is "<full path> - Chrono Text", with "*" in front while the
   current document has unsaved changes, and "new <n> - Chrono Text" for a new file (see Documents and tabs). Preferences › Window can
   leave out the folder: "*notes.txt - Chrono Text".
2. The window and the taskbar show the application icon, `art/chrono-text.svg`.
3. The window remembers its size and position, kept at 100% so it opens right at every UI scaling, and opens
   maximized again when it was closed maximized. The first time it opens at 1000 x 800 at 100%, centred on the
   desktop. Its content is never smaller than 320 x 180 at 100%. Every window that remembers its place opens exactly
   there, however often it is closed and opened.
4. By default only one Chrono Text runs per person: a second start brings the running window to the front and ends. Preferences › Window ›
   Multi-instance › More than one instance and `-multiInst` can give a start a window of its own ("More than one instance" below).

### Languages

1. Every text the user sees is translated; the program is written in US English and comes in twelve more languages: Danish, Dutch, British
   English, Finnish, French, German, Italian, Japanese, Norwegian, Portuguese (Portugal), Spanish and Swedish. Preferences › General chooses the
   language. The names of keys are those that Qt's menus show in the same language. No menu and no window has an underlined letter twice, and where
   a language has too few letters, some items have none. Noto Sans JP comes with the program and is used only where the computer has no Japanese font.
2. A change of language shows at once in every menu, without a restart.
3. At start the program shows the stored language when it has it, else the computer's language when it has it, else
   US English.
4. The desktop's menu shows "Text Editor" and "Edit text and source code" in the language of the desktop, in the same twelve languages (the owner, 24 December 2026).

### Theme, fonts and UI scaling

1. The window, the menus and every dialog are drawn in the Chrono palette, Light or Dark, with Qt's Fusion style;
   the default is Follow the system, which follows the desktop while the program runs. The editing area keeps its
   own colours.
2. `--dark` and `--light` choose the theme of one run; the stored theme does not change.
3. The program's font is its own Noto Sans at 10pt, in every part of it, the menus included; the desktop's font is
   never used, also when it changes while the program runs. Noto Sans and Noto Sans Mono ship with it; Cascadia Code, Cascadia Mono, Source Code Pro and Roboto Mono too (regular, bold, italic and bold italic), for the editing area alone. The editing area keeps
   its own font.
4. The whole program is drawn at the UI scaling (50% to 200%, in steps of 5%, default 100%); the editing area's own
   size stays with View › Zoom.
5. Keys of the UI scaling (the owner, 14 December 2026): Ctrl+Alt++ (also Ctrl+Alt+=) one step of 5% larger, up to
   200%; Ctrl+Alt+- one step smaller, down to 50%; Ctrl+Alt+0 back to 100%. The whole program shows the new scale at
   once, and it is stored at once, so the program opens at it next time.
6. Beside the main window there are four kinds of windows, those of points 1 to 3 and those of point 8, all in the program's colours, icons and scale. None has a minimize button.
   1. A dialog box (the shared CDialogBox): the messages, the questions and Summary. It blocks what is behind it, can't be resized, and is as
      large as its contents, but at least 420 wide at 100%. Its title is always shown in full; only a too narrow screen may cut it (the owner,
      23 December 2026). The progress of Find in Files looks the same, and blocks nothing.
   2. A window with fields (the shared CDialogWindow): Rename, Go to..., Find in these search results, Save Macro, Change Text, the window for
      the name of a theme, Import, Export and the window of a custom text. It blocks what is behind it, can be resized, has no maximize
      button and remembers nothing.
   3. A normal window on top (the same class): Preferences, Keyboard Shortcuts, Theme Editor, Edit Macros, About, Find, Find Characters in
      Range, Column / Multi-Selection Editor and Run a Macro Multiple Times. It blocks nothing: the user can select and copy text in the main
      window meanwhile. It can be maximized, except Find, whose height is fixed. It opens in the middle the first time, and after that where
      and as large as it was left.
   4. A dialog box and a window with fields open in the middle of the main window every time, also from another window of the program, or of
      the screen while the main window is not visible. Their buttons stand in the same order on every desktop.
   5. A window with fields is never smaller than what shows everything, and has no largest size. A message in it goes on over more lines, also
      in a word that is too long, and the window becomes as high as that needs, also while the user makes it narrower.
      It stands in the 24 pixels between the last field and the buttons, which stay 24 with and without a message.
      OK and Cancel have their icons in every window, also where OK is called Import or Export; on Windows buttons have none. The windows of
      Import and Export have a tick box for each part and never scroll.
   6. What is blocked gets no keys and no mouse, can't be closed by its close button, and goes on working: it can be moved, minimized and
      maximized. A dialog stands above this program only, never above another.
   7. The desktop makes the title bar, and KDE gives buttons that a window doesn't ask for: on Wayland a minimize button to every window, and everywhere a
      maximize button to every window that can be resized. So Find, whose height stays the same however it is resized, gets one too in KDE, and is as large as the screen while it is maximized. On X11 none of these windows has a minimize button in KDE either, nor has a window for files, colours or printing; they are not in
      Alt+Tab there (the owner, 23 December 2026). Only one that opens while the main window is minimized or in the system tray still gets the button there.
   8. A window for a file, a folder, a color or printing opens at the size and place where the user left it, also after a restart, and however it was closed: OK, Cancel, Esc or the close button
      (the owner, 24 December 2026). It blocks what is behind it. Each kind has a size and place of its own: Open, Save As, Save a Copy, Load Session, Save Session, Export Theme,
      Import and Export (one of each, wherever they are opened from), the folder in Preferences, in Find in Files and of Folder as Workspace, the color window, the Print window, and the window for
      the file it prints to. The first time it opens in the middle of the main window, also from another window. When it would stand partly beside the screens, it opens at the nearest place
      where it is whole; one from a screen that is gone opens in the middle of the main window again. The Print window opens with its Options open when they were left open. The color window has one size, that of its contents. On Wayland the desktop places every window, so only the size comes back there. The Print window of Windows, and a window for
      files that the desktop puts in the place of this program's, are the system's: it decides where they open.
7. Preferences › General has two columns of UI themes: Light, Dark and Follow the system at the left, High-contrast light, High-contrast dark and Custom at the right (the owner, 25 December 2026).
   1. The two of high contrast are for people who see little: white and yellow text on black, or black text on white with blue for what is active; clear borders on fields, buttons, groups and menus, and a focus line of two pixels. Every text has a contrast of at least
      7 to 1 with what is behind it, also in the editor themes Chrono High Contrast and Chrono High Contrast Light; gray text of what is switched off can still be read and still differs. What only marks something, such as the selected row of a
      list, the active tab, selected text in the text area, arrows and the signs of messages, has at least 3 to 1 with what is beside it: a selected row and an active tab have an outline, yellow on black and blue on white, and selected text is black on light blue, or white on dark blue. The 7 to 1 also holds for every color of the code on a mark, whose background is therefore pale or dark; its border is what marks it. In those editor themes the current line, the matching brackets, the same word elsewhere, matching tags, search results and the marks have a border.
   2. Custom shows the colors of an imported UI theme or VS Code theme (item 17.5 of the text and its themes) and is gray while there are none. "Import Theme..." to the right of it, always visible, takes such a file, shows the colors at once and chooses Custom; OK or Apply keeps it, Cancel brings back the former theme. The file says light or dark; that chooses between "Theme in light mode" and "Theme in dark mode"
      and between the two sets of icons. When its colors are gone or damaged, the program follows the system and Custom is gray again. A factory reset keeps the colors, as it keeps own themes;
      an export has them as "User-interface theme".

### Menus

1. The menu bar holds File, Edit, Search, View, Encoding, Language, Settings, Macro and Help, in that order. Each menu holds the items of the reference
   program's menu of the same name in its default English form: the same texts, underlined letters, separators,
   submenus, order and default shortcuts.
2. The items that only make sense on Windows are replaced (the owner, 14 December 2026): "Explorer" becomes "File
   Manager" (also in Edit › On Selection); "cmd" and "PowerShell" become one item "Terminal"; "Move to Recycle Bin"
   becomes "Move to Trash"; "Read-Only Attribute in Windows" becomes "Read-Only Permission", which changes the file's
   write permission; the browsers Edge and IE are left out. The item that names the reference program names Chrono
   Text instead.
3. The recent files list and its commands are in the File menu just above Exit, while the list is not empty (see
   Documents and tabs).
4. An item whose behaviour is not built yet is shown greyed out (the owner, 14 December 2026). An item whose behaviour
   already works is enabled (the owner, 14 December 2026).
5. Edit › Cut, Copy and Paste also work with Shift+Del, Ctrl+Insert and Shift+Insert; the menu shows only the first
   shortcut. The items of View › Fold Level and Unfold Level are exactly "1" to "8".
6. The last menu, Help, has no underlined letter (Alt+H is View › Hide Lines) and ends with About, with F1 (the owner); its
   other items come later. Keys given to About before the menu had this name are kept. About
   opens the shared Chrono About box with the program's name, version, icon and licence, the link to the GitHub repository and
   Check for Update (cpp-application-requirements.md, section 11). It keeps its size and place.
7. The underlined letters of the menus show only while the keyboard uses the menus (the owner, decision 66); those of
   every window, page, question and message, on buttons, boxes and labels, only while Alt is held (the owner, decision
   180). They go when Alt is released or the window loses the focus, and nothing moves or changes size. Alt with the
   letter works all the time, also when nothing shows it, and so does a letter that works alone in a message. Windows
   that the desktop draws are its own. The menu bar:
   1. Alt shows them in the menu bar. Alt released, with no other key, mouse button or wheel used in between, gives the
      menu bar the focus with File highlighted and not opened; moving the mouse does not matter.
   2. Then Left and Right choose a menu, going round; Down, Up or Enter opens it; a letter opens the menu that has it. A
      menu opened with the keyboard shows its underlined letters.
   3. Alt or Esc goes back to where the focus was, with the same caret and selection. Esc in an open menu first closes
      only that menu; Alt closes it and goes back at once.
   4. Alt + letter opens that menu at once. Choosing an item, a click and another window end it. A shortcut such as
      Ctrl+S runs and ends it.
   5. Alt used with another key or the mouse, column selection included, never goes to the menu bar.
   6. F10 does the same as Alt, unless a command has that key.

### Documents and tabs

From the reading chat's descriptions `02a-files-and-tabs.md` (sections 1 to 12) and `02b-languages.md` (sections 1
to 4), and the owner's decisions.

1. New (Ctrl+N) opens an empty tab at the end, named "new <n>" with the lowest number no open new tab uses; a new
   file is UTF-8 without BOM with Unix (LF) line endings.
2. Open (Ctrl+O) asks for one or more files in a dialog titled "Open", which starts with the file type "All types (*)" ("*" and not
   the reference program's "*.*", which would hide the many Linux files without an extension). Behind it stand the languages, in the
   order of the Language menu: the long name and the extensions, such as "Python file (*.py;*.pyw)"; a language without extensions, or
   switched off in Preferences › Programming Languages, is not there. Each file opens in a
   new tab at the end; the last becomes current. A file already open (same full path) only becomes current. A file
   that does not exist is created after the question "Create new file"; a file in a missing folder, or one that
   cannot be read, gives an error. A folder opens every file in it and its subfolders, asking first above 200
   files. When the only tab is an unchanged empty new tab, the opened file takes its place: that tab
   closes (Open, files given at start, recent files, Open All Recent Files). File › New never replaces a tab, and a
   new tab with text in it, or one of several tabs, stays. In an opened file Enter inserts the file's first
   line ending (CR LF, CR or LF).
3. Save (Ctrl+S) writes the file; a new file goes to Save As. A file without write permission is refused ("Save
   Failed - File is Read-Only"), and so is Save As or Save a Copy As over such a file. Save As (Ctrl+Alt+S) uses Qt's own save dialog with the same file types and the tick box
   "Append extension", see item 3a; a path open in another tab is refused and that tab becomes current. Save a Copy As
   writes the text elsewhere and leaves the tab as it was, with a check box to open the copy. Save All
   (Ctrl+Shift+S) saves every changed tab, after the question "Save All", "Are you sure you want to save all modified files?" with
   Yes (the default), Always Yes and No; it is not asked when only the current tab has changes. Always Yes never asks again. A full disk or a failed write shows an error and keeps the unsaved
   changes; where the folder allows, the old file stays whole when writing fails.
3a. "Append extension" (on, kept) and "Save As starts with All types" in Preferences › Files › Opening and saving are one setting, each
   other's opposite, for Save As and Save a Copy As.
   1. On, the dialog starts with the language of the file, and a name without an extension gets the first extension of the chosen type.
      Off, it starts with All types and nothing is added. With All types nothing is ever added.
   2. Switching it off chooses All types, switching it on the language type chosen last; choosing a language type switches it on.
   3. Choosing another language type changes the extension that the name has into the first one of that type, in the field. All types
      changes nothing, and nothing else changes the name. A name with only a dot in front, such as ".bashrc", has no extension to change.
   4. A file that already has a name without an extension, such as Makefile, starts with All types, so that its name stays.
   5. The question before writing over a file looks at the final name, with the extension that was added.
4. Close (Ctrl+W), Close All (Ctrl+Shift+W) and Close Multiple Documents (all but active, all but pinned, all to the
   left, all to the right, all unchanged). A tab with unsaved changes asks "Save file "<file>" ?" with Yes, No and
   Cancel; when more than one file to close has unsaved changes, also "Yes to all" and "No to all". Yes on a new
   file opens Save As, and cancelling it cancels the close. Cancel stops the whole command. After closing the
   current tab the one to its right becomes current, else the one to its left. There is always one tab: closing the
   last leaves an empty "new <n>" tab, unless Preferences › Window › Tabs says that it leaves the program.
5. Each tab shows the file name ("&" as it is), a pin button and a close button. With unsaved changes a round dot stands left of the name: #5050FF, 11 pixels across at
   100%, the same on every tab and in the two UI themes that come with the program (the owner, 16 December 2026). Without them there is no icon and no empty place for one; the tab gets wider when the dot comes
   and narrower when it goes. A file that is read-only on disk or in the program, or can't be reached, has an icon; with unsaved changes the dot stands in its place. Preferences › Window › Tabs
   has a set of icons instead: a green ring with a check, an orange disc with "!" (which goes before read-only), a grey ring with a slash. Tabs can be dragged to another place. The current tab carries a coloured bar on top and has its own background (the theme's
   color of a selected tab, where the others have its color of a tab); the names of the others are
   dimmer. Only the active tab shows its buttons, and a pinned tab always its pin; what doesn't show takes no room, and the name stands in the center
   of what is left (the owner, 16 December 2026). Preferences › Window › Tabs changes this. The second click of a double click on an inactive tab is never one on a button that
   came under the mouse with the first.
6. With the default settings of Preferences › Files › Startup, Exit does not ask (decision 12): the open tabs are kept, unsaved changes included, and the next start shows them
   again in the same order, with the same current tab and pins, and new files keep their "new <n>" names. Every tab,
   also one that isn't shown at the start, comes back exactly as it was left: the same part in view, up and down and
   sideways, and the same caret and selection. Of several carets or a column selection only the main one comes back. The
   caret may then be out of view, as it was or because the window is smaller; the first key or click scrolls as usual. When the
   file changed since, the places are limited to what exists, and a sideways scroll with no text left to see there
   goes back to the start of the lines. A list of an older version opens each tab at its caret. A
   copy of every tab with unsaved changes is written every 7 seconds when something changed, so a crash loses at
   most those seconds; the files themselves are untouched until the user saves. A kept file that is gone at the next
   start asks "Keep non existing file". When the tabs cannot be kept (a full disk, a folder that cannot be made),
   Exit asks about every unsaved document as Close All does, and Cancel keeps the window open; once answered, the
   tabs kept before are forgotten, so the next start begins with one new tab.
7. The recent files list (02a section 8; how many and how they show is set in Preferences › Files › Recent files): the files closed most
   recently, newest first, at most 10, each once; an
   open file is never in it, and a file saved under a new name puts its old path in it. It is kept between starts.
   While it is not empty the File menu shows it just above Exit: the entries "&1: <path>" to "1&0: <path>", then
   Restore Recent Closed File (Ctrl+Shift+T, opens the top entry), Open All Recent Files and Empty Recent Files List.
   An entry opens its file as Open does.
8. A file changed or deleted by another program (02a section 9): the current file is checked when its tab becomes
   current and when the window gets the focus back. Changed: the question "Reload" (with No as the default when the
   tab has unsaved changes); Yes reads the file again, No keeps the tab's text as unsaved changes. Deleted: the
   question "Keep non existing file"; Yes keeps it as unsaved changes, No closes the tab. Each change asks once.
   Reload from Disk (Ctrl+R) reads the current file again, asking first only when it has unsaved changes. Every
   reload keeps the lines in view and the caret with its selection at their line and place in it, as far as the new text
   has them, unless Preferences says to go to the last line.
9. Files and folders given at start open as Open opens them (decision 20); a second start hands them to the running
   window, which opens them and comes to the front, unless that start has a window of its own ("More than one instance" below). Arguments that start with "-" are options, not files.
10. Encodings (02a section 10; decisions 13 and 15). The text is held as Unicode; the encoding says how the file's
    bytes are read and written. On opening: a BOM decides (UTF-8-BOM, UTF-16 BE BOM, UTF-16 LE BOM); then an XML
    or HTML declaration; plain ASCII, an empty file and valid UTF-8 are UTF-8; then the character set the library
    uchardet recognises (never TIS-620); then UTF-16 LE without a BOM; else ANSI, which is Windows-1252. (Valid UTF-8
    comes before uchardet because uchardet misreads short UTF-8 text, and bytes of another set almost never form
    valid UTF-8.) Saving writes the file in its encoding, with its BOM; a character the encoding cannot hold is
    written as "?", and a byte the character set does not define is kept and written back unchanged. New files are
    UTF-8. Reload from Disk, a reload after a change on disk and the next start read the file again in the tab's
    encoding, also one the user chose, unless the file now starts with a BOM.
11. The Encoding menu: the current tab's encoding has the radio mark. Switching between the Unicode forms changes
    only how the next save writes the file (the tab gets unsaved changes), and so does switching between ANSI and
    UTF-16. Switching between ANSI and UTF-8 (or UTF-8-BOM) reads
    the same bytes the other way ("é" in UTF-8 becomes "Ã©" under ANSI, and back). A character set, or an upper item
    while the file was read in a character set, reads the file again from disk in that encoding: with unsaved changes
    it first asks "Save Current Modification" (Yes saves first, No cancels), with only an undo history it asks "Lose
    Undo Ability Warning". "Convert to" keeps the characters and writes them in the new encoding at the next save.
12. Line endings (02a section 11): the first line ending in the file decides what Enter inserts (Windows CR LF,
    Macintosh CR, Unix LF); a file without one, and a new file, gets Unix (LF). Mixed line endings stay as they are.
13. The status bar (02a section 12) shows six fields for the current tab, left to right: the language's long name
    ("Normal text file" for Normal Text), "length: <n>    lines: <n>" (the length in bytes of the text as
    UTF-8), "Ln: <n>    Col: <n>    Pos: <n>" (Col counts a tab as the columns it takes; Pos is the byte position plus
    1), the line endings ("Windows (CR LF)", "Unix (LF)" or "Macintosh (CR)"), the encoding, and "INS" or "OVR"
    (Insert switches it). With a selection Pos becomes "Sel: <characters> | <lines>"; a column selection shows
    "Sel: <rows>x<widest row>" with " = <characters>" when every row is as long, else " -> <characters>"; several
    selections show "Sel <count> : <characters> | <lines>", with "..." for the lines above 99 selections. Numbers have
    the thousands separator of Preferences › Regional Formats, also in the short forms and the tooltips, and follow it at once.
    The column of a caret past the end of its line is the one it stands in.
    1. No field has a fixed width, because the length of a text depends on the language of the program. One routine
       measures the texts shown and gives every field its own text's width plus an equal share of the room that is left,
       at every window width (the owner, decision 75). Every text stands at the left of its field, and the first field
       at the left edge. A field without a text takes no room. Texts never overlap.
    2. With too little room the texts give way in this order: the language, cut off with "...", such as "Normal te...", and
       gone when fewer than 6 letters fit; the explanation some encodings have ("OEM 860 : Portuguese" becomes
       "OEM 860", "Big5 (Traditional)" becomes "Big5"); the words of the size ("1,804 / 26"), of the line endings ("CR LF",
       "LF", "CR") and of the position ("1 : 1 : 1", "1 : 1 : 120 | 3", "1 : 1 : 3x12 = 36", "1 : 1 : 2 : 12 | 2"); at last
       the size, the line endings and the position as a whole. With more room they come back in the opposite order.
    3. The encoding and INS or OVR are never left out for want of room. A number is never cut off.
    4. Nothing moves while typing or moving the caret, unless a text needs more room than its field has. All is measured
       and divided again when the window width, the UI scaling, the language of the program or the current tab changes.
    5. Hovering a shortened text shows the full text as a tooltip; a text that is whole has none. The one exception is INS or
       OVR, which always has a help text: "Insert: typing moves the text behind it. Click or press Insert to change." and
       "Overtype: typing replaces the text behind it. Click or press Insert to change."
    6. One thin line, one pixel wide at every UI scaling, in the theme's color of the separators in a window stands between every two
       fields shown, just before the text of the next one. None stands before the first field or after the last, and a
       line never touches a text (the owner, decision 77).
    7. A right click anywhere on the status bar opens a menu with six tick boxes, all on at first: Text type, Length,
       Position, Line endings, Encoding, Edit mode. Each shows or hides its field at once, and the room is divided again. The
       menu stays open while ticking; Esc or a click elsewhere closes it. The choice is kept for the next start. A field that
       is switched off never comes back by itself. With all six off the empty bar keeps its height, and a message still
       shows in it.
    8. A left click on the language opens the Language menu, on the line endings the menu Edit › EOL Conversion, and on the
       encoding the Encoding menu, at the mouse: the same menus, with the same marks. A click on INS or OVR changes it, and
       the text keeps the focus. A double click does the same as one click. A click on the position opens Go to.... Length does nothing yet.
14. Languages (description 02b; decision 19). The program ships the reference program's `langs.xml` unchanged
    and reads it for the languages' extensions; a user's own copy in `~/.config/chrono-text/langs.xml` is read in its
    place. The languages are coloured by the theme (item 18).
15. The Language menu, after Encoding: "None (Normal Text)", then the languages in letter submenus A to V (KIXtart, XML
    and YAML as single items), then the User Defined Language part ("User Defined Languages" below), with the languages of the user at the end. The current tab's language
    has the radio mark; choosing one gives the tab that language and shows its long name in the status bar, and the
    choice sticks through Save As and the next start. Preferences › Programming Languages says which languages the menu has, and whether
    they stand in submenus or in one list.
16. A file's language is recognised when it is opened and when it is saved under a new name (unless the user chose
    one): first by the user's own extensions of Preferences › Programming Languages, then by those in the theme in use (a `<LexerType>`'s `ext`, ignoring case), then by the languages that the user defined, then by its
    extension, ignoring case, with the later language of `langs.xml` winning a shared one (`.tex` is
    TeX); then a file name such as `Makefile`, `CMakeLists.txt`, `SConstruct`, `Rakefile` or `PKGBUILD`; then the
    first line (`#!` with `sh`, `python`, `perl`, `php`, `ruby` or `node`; `<?xml`, `<?php`, `<html`,
    `<!DOCTYPE html`, other `<?`). A new file is Normal Text.
17. Themes (description 03; decisions 24, 25, 513 to 523). The program ships 26 themes, 6 light and 20 dark, among them Chrono
    Light (`chrono-light.json`), Chrono Dark (`chrono-dark.json`), Chrono High Contrast Light (`chrono-high-contrast-light.json`) and Chrono High Contrast (`chrono-high-contrast.json`), the first themes in light mode, in dark mode, in high-contrast light and in high-contrast dark. A theme is a JSON
    file that says whether it is light or dark, and which program and version saved it.
    1. A theme has layers and holds only the colors that it gives itself. A color of a part of a language comes from the first that has it: the language in the theme; the
       theme's standard color of that kind of part (Comments, Keywords, Strings and so on, 19 kinds); the standard color of Chrono Text; and for a part of no kind, Chrono Text's
       own color for it, if there is one, then normal text. Text and background go their own way. Chrono Text's standard colors are inside the program, one set for dark and one
       for light themes, so a theme without any color can be used too. They also have the colors of a terminal, of changed lines and of search results, and the font of MS-DOS Style.
       Every part of the whole text area (normal text, the margins, the selection, the caret, the line with the caret, line numbers, marks, brackets, links, the lists and so on) can also
       be given to one language: first the language in the theme, then the theme for all languages, then the standard of Chrono Text. In every tab its own language counts, also in two
       areas beside each other, and at once when the language of a tab changes (decision 156). Line spacing is the exception: it is of the whole text. The file has these parts under "general"
       in the language; an exported XML theme leaves them out, because that format can't hold them.
    2. The user's own themes and the changed copies of shipped themes are in `~/.config/chrono-text/themes/`. A changed copy has the name of the shipped theme and holds only
       what the user changed. A file that cannot be read falls back to the shipped theme.
    3. Themes of before 1.2.155 were XML files. At the first start each one in the user's folder is converted once; the XML files stay as they are. One with the name of a shipped
       theme becomes a changed copy. A JSON theme with that name stays, and the XML one is skipped. A converted theme that is deleted later doesn't come back, also after Delete
       All Settings. Files that can't be converted are named in one message at that start; one that couldn't be written is tried again at the next start.
       A converted theme looks as it did; a part that the XML file doesn't name has its standard color, not that of normal text.
    4. A saved name of an XML theme finds the JSON theme of that name, also in an imported settings file. The old defaults, `stylers.xml` or `DarkModeDefault.xml`, are read
       as Chrono Light or Chrono Dark; in an imported settings file the user's copies of those two are Classic Light and Classic Dark.
    5. Themes of VS Code (decisions 165, 275, 276, 690). They are taken wherever something can be imported, recognized by what is in them,
       also with comments and a comma too many. Such a file can hold two parts, for which Import has its tick boxes:
       1. "Editor theme" makes a theme with the name of the file. It looks as in VS Code: what the file lacks is the color that VS Code itself shows
          then, in a dark, a light, a dark high contrast or a light high contrast theme, and a color that follows another one there follows it here too. Of the rules for a kind of text the most precise one counts, and a rule for a scope counts for those inside it; an escape sequence without a rule looks like the string around it, and any other kind of text without one is normal text. Bold, italic and underlined are off where the file doesn't name them. Only the tab colors 1 to 5 come from
          the program's own theme, because VS Code has none. Its borders become "Border color:"; the border that VS Code gives the current line by itself counts only when the file gives that line neither a background nor a border (decision 702). Backgrounds in the rules for kinds of text aren't taken: VS Code doesn't show them. A file that names another one with "include" is read together with it when that lies in the same
          folder. In a window the theme is chosen for its mode at once (decision 696); from File › Import... "Activate theme after import" decides (Import and Export, 2.4).
       2. "User-interface theme" becomes the theme Custom in Preferences › General. There is one: a new import replaces it. What the file lacks is as VS Code shows it, as with the editor colors. Only a text
          below a contrast of 3 to 1 with its background gets another shade, until it has that; what is switched off is left alone.
       3. What counts at once and what waits for Apply: Import and Export, 2.3.
       4. The export "VS Code theme (*.json)" writes one file with the colors of the text and of the window ("type", "colors", "tokenColors"). Imported again it gives the same colors for all that the format can
          hold. The window's colors are those in use when they are of the same mode as the theme, else those of our own UI theme. VS Code itself takes a theme as part of an extension; none is made.
18. Colouring (description 03 sections 3, 4 and 6). Every tab is coloured by the theme when it is added and whenever
    its language changes: the Default Style (colours, font, size, font style), every style reset to it, then the
    language's Lexilla lexer with its keyword lists (02b section 5 and 03 section 4.2, each with the theme's extra
    words), its sub-styles (the theme's style 128 the first) and its lexer properties, then the language's styles in
    file order, then the global styles line numbers, brace highlight, bad brace and indent guide. Normal Text
    and a language without styles in the theme keep the Default Style everywhere; MS-DOS Style has one style of its own, with
    the font Lucida Console when the theme gives it no font, and 10 points when it gives no size (the owner, 18 December 2026).
    A part of the text area that the theme doesn't have has the color of normal text: its background for a background, its
    text color for the rest. So it is with the line numbers, the margins of the bookmarks, the changes and the fold signs, the fold signs, the arrows at
    hidden lines, and the signs for spaces, line ends and other characters. It never has a color of the desktop or of the theme before. Three keep a color that can be seen:
    the selection, the caret and the vertical edge. The mark of a changed line without a background has its own text color, or it couldn't be seen.
    The line numbers and the margins of the bookmarks, the changes and the fold signs are the exception (decision 252): without a background of their own, switched off or not in the theme, they have that of the same margin in Chrono Dark when the text is dark (its background darker than its letters), in Chrono Light when it is light.
    A color that is switched off (the owner, decision 150) doesn't exist: a background is TRANSPARENT, so that what is behind it shows, and that is not "the
    background of normal text". A bracket on the line with the caret has the color of that line behind it, a sign or a mark of a changed line shows its margin, a margin
    the text area, and a mark shows the mark below it. A text has the color it has without that one: a bracket, a symbol and a link under the mouse that of the letters there.
    The selection, the carets and the vertical edge must be seen, and get the standard color of the program for a light or a dark theme.
    First of all a color that is off in a theme is that of the layer above it (item 17); what this item says is for a color that no layer has.
    Nine parts are only in the themes of this program: the bookmark sign (edge and inside), the arrows at hidden lines, the line below folded lines,
    links, the Auto-Completion list and its chosen line, the parameter box and its current parameter, and text typed with an input method. The
    rule above isn't for them: without a color of its own the bookmark sign is blue, the arrows have the color of the fold signs, the line and the
    links that of normal text, the list those of every list in the program, the box those of a tooltip, and the input method blue. The Theme Editor shows the color in use, and
    only a color that the user chooses comes into the theme file.
    Markdown (md, markdown, mdown, mkd), Dart (dart), Zig (zig, zon) and F# (fs, fsi, fsx, fsscript) are languages as
    all others. The shipped themes have no colors of their own for them: they have the standard colors.
    HTML, PHP, ASP and JSP have the styles and keywords of html, the JavaScript inside it, php and asp together. In an
    Escape Sequence or ErrorList text the sequences color the text after them; in an Escape Sequence text a line without any is normal text. Objective-C uses the C++ lexer
    with lists 0 to 3. A font the system lacks (a theme can name any font) becomes
    the font of Preferences › Text area › Theme (Cascadia Mono at first; the owner, 17 December 2026), and Cascadia Code or Cascadia Mono with "PL" or "NF" behind its name the plain one that ships with the program; sizes are points, and Zoom scales on top. The lexer colours the text as it is drawn, so a very
    large file opens without a wait.
19. The named global colours (03 section 5), all fully opaque: the current line's background (the current line is
    shown, as in the reference program), the selection's background (the selected text keeps its colour, unless the theme
    file says `"selected-text-color": true`, as Chrono High Contrast does; also without the focus), the extra selections, the caret, the extra carets, the fold margin and the white space
    symbols. The line-ending and non-printing marks get their colours with View › Show Symbol.
20. Chrono's Light, Dark or Follow the system decides which of the two chosen themes colours the text: the one for
    light mode (`chrono-light.json` by default) or for dark mode (`chrono-dark.json`). Switching recolours every tab at
    once.
21. EOL conversion (description 04). Edit › EOL Conversion's three items, Windows (CR LF), Unix (LF) and Macintosh
    (CR), without default shortcuts, convert every line ending in the current tab, mixed ones included, to the chosen
    one, and Enter inserts it from then on; the status bar shows it at once. The tab gets unsaved changes; the file
    changes only when saved. The conversion is one undo step, and undoing it keeps the chosen line ending. A
    tab that is read-only in the program is not converted. The item of the current tab's
    line ending is greyed out, following the current tab. The line ending is kept between starts.
22. Column selections (description 05 sections 1 and 2): Alt + drag selects a column, also when Alt is pressed
    during a drag; Alt+Shift with the arrow keys, Home, End, Page Up and Page Down extends one. A column may reach
    past the end of short lines (virtual space); elsewhere the caret stays in the text. Typing, Backspace and Delete
    work on every row, rows shorter than the column get spaces first, and each edit on all rows is one undo step.
    Copy and Cut put a column on the clipboard as a column; Paste into a column of as many rows puts one line on each
    row, and at one caret pastes it as a block. Left, Right, Up, Down, Home, End, Enter and Backspace turn a column
    into one caret per row; Escape leaves one caret. Preferences › Editing changes the caret in the text and the carets per row.
23. Several carets (05 section 3): Ctrl + click adds a caret, Ctrl + drag a selection. Typing, Backspace, Delete,
    Enter and Paste act at every caret; Paste with as many clipboard lines as carets puts one line at each. Delete at
    a line end removes the whole line ending (CR LF too) at every caret. Escape leaves only the main caret.
24. Edit › Begin/End Select (Ctrl+Shift+B) and Begin/End Select in Column Mode (Alt+Shift+B) (05 sections 1.4 and
    5): the first use marks the start at the caret and checks the item; the second selects from the start to the
    caret, as a stream or a column, and removes the check. While one is started the other is greyed out. Each tab
    keeps its own start. Edit › Column Mode... shows the message "Column Mode Tip" with the three ways to select a
    column (05 section 1.5).
25. The Column Editor (05 section 4): Edit › Column Editor... (Alt+C) opens "Column / Multi-Selection Editor", not
    modal, with "&Text to Insert" and "&Number to Insert" ("&Initial number:", "Increase b&y:", "&Repeat:",
    "&Leading:" None, Zeros or Spaces, and Format "&Dec", "&Hex", "&Oct", "&Bin" with a-f or A-F for Hex); the fields
    of the unchosen kind are greyed. OK inserts and closes it: at each row of a column or each of several carets,
    replacing what is selected there and leaving the rows selected around it, with spaces first in virtual space;
    otherwise from the caret's line to the last line at the caret's column, padding short lines with spaces. One undo
    step. Numbers start at Initial number, grow by Increase by, and each is used Repeat times (0 counts as 1); an
    empty field is 0. A field with a character its format does not use shows the balloon "Invalid Numeric Entry",
    "Entered string "<text>":" and the format's rule; nothing is inserted and the dialog stays open. Leading Zeros or
    Spaces pad every number to the width of the larger of the first and the last. The values are kept between
    starts.

### The Preferences window

1. The Preferences window follows `cpp-application-requirements.md` sections 2 to 7, 10, 12 and 19 (decision 27), built as
   shared code in the Chrono C++ library (`src/chrono/sections_window/`) that names nothing of Chrono Text.
2. CSectionsWindow: a resizable window with the section list, wide enough for every name also with its scroll bar and at least 180 at 100%, the page of the chosen section, which scrolls, and a
   row of buttons with three places; its size and place are remembered. Sub-sections stand indented, and their
   section is only their header: it is never selected. A click on it is a click on its first sub-section, and the keys pass over it, up and down.
3. CPreferencesWindow: "<Program> - Preferences", with Restore Defaults left, and OK, Apply and Cancel right, in the
   desktop's own order. Every change takes effect at once. Apply is greyed while nothing differs from what was saved. Cancel, Esc and the close button
   ask "Save the changes you made in Preferences?" (Discard, Save, Cancel) when something was not saved; Discard puts
   everything back. Restore Defaults asks first and changes only the active section. Enter never presses OK. The window scales with the UI
   scaling; at 100% its content opens at 760 x 600 and is never smaller. Keyboard Shortcuts is the same. That smallest size is fixed: the same in every language, whatever the pages, the list or the buttons need, and neither window grows by itself (decision 720). The Theme Editor opens at 854 x 794 and is never smaller than 760 x 600. A size the person gave a window earlier is kept; only the smallest size applies to it. The buttons under the page always have the same room between them, at every scaling. In Preferences and Keyboard Shortcuts they are whole at 760 in every language; the Theme Editor is never narrower than they need.
   A page of Preferences or Keyboard Shortcuts that needs more room than its window has gets a scroll bar, also one at the bottom. No page of the Theme Editor has a scroll bar at the bottom at the first size of its window, also with a wider font
   or in a language with longer words. In all three the fields for a folder or an address take the room in their row and get narrower first, down to about 120 pixels at
   100%, and long words go on a second line. Where a page of the Theme Editor needs more room, the window is wider: never narrower than its widest page needs (decision 643).
4. Settings › Preferences... (after Language, Ctrl+,) opens the window, or brings the open one to the front.
   Leaving the program asks about unsaved changes in it first. The window always stays above the main window, which stays
   usable, and not above other programs; it can be maximized, not minimized (the owner, 23 December 2026). Of it, Find and the questions, what
   opened last is in front.
5. General: Language (US English and the languages this version has a translation of, by name, the one in use first;
   the default is the computer's language when it is one of them, else US English, and a kept language without a
   translation counts as US English), User-interface theme (Light, Dark, Follow
   the system), User-interface scaling (50% to 200% in steps of 5%, applied when the slider is released or by an arrow key,
   the only keys that move it), Check for updates (Daily, Weekly, Monthly, Quarterly or Never, Daily at first; Check Now looks at once) and, last,
   Factory reset. The first look by itself comes a few seconds after the start, so the window never waits for it. A new version is
   offered in a box, which can also skip it; downloading, installing and Restart each have a box of their own (the one of installing has a full bar with moving stripes, in the colors of the theme; decision 714), and Restart leaves as Exit
   does (cpp-application-requirements.md, section 11). "Delete All Settings" asks first, in words that say what is deleted (every setting, the keyboard shortcuts, custom texts, own keywords and extensions, and the changes to the shipped themes) and what is kept (files, unsaved texts and own themes); Reset deletes the settings file and the changes to the shipped themes, and starts the program
   again, once the old one is gone. The open tabs and their unsaved changes come back.
6. Regional Formats, between Search and Languages (the sidebar: General, Text area, Editing, Window, Files, Search, Regional Formats, Languages,
   Printing; the owner, 17 December 2026): Date (the short and the long date, with one "Follow the system" for both; the owner, 24 December 2026), Time and Numbers (the thousands separator and the decimal separator). Every number the program shows follows
   it, and so do the dates and times of Edit › Insert, custom texts and printing. What other Chrono programs have here besides (the currency, First day of the week, Measurement system,
   Temperature) isn't shown, because Chrono Text has no use for it; values kept by an older version stay in the settings, also after Restore Defaults. A group follows the
   computer's own settings until "Follow the system" is unticked; it then starts from the computer's values.
   Every group shows an example, which follows every change at once. Only the thousands separator may be empty.
7. Text area: how the text in the editor looks, never the program's own windows. Its sub-sections are Theme, Caret and
   lines, Margins, Highlighting and Special characters; Text area itself has no page. A change shows in every open tab
   at once.
   1. A setting that can never be changed is not shown (the owner, 15 December 2026). A setting whose function does not exist yet is grey, with its label: it shows its default, changes nothing and is
      not stored. A setting that counts only while another is on stands indented under it, and is grey while that one is
      off.
   2. Theme. "Theme in light mode", "Theme in dark mode", "Theme in high-contrast light" and "Theme in high-contrast dark" each choose one of the shipped themes or the
      user's own, by the name of its file, without ".json". The lists for light mode and high-contrast light have only light themes, those for dark mode and high-contrast dark only dark ones; a theme of the other
      kind that was chosen before stays in use, and in that list until another one is chosen. The six themes of the program have their own names: "Chrono
      Light" (`chrono-light.json`, the default in light mode and first in the list), "Chrono Dark" (`chrono-dark.json`,
      the default in dark mode), "Chrono High Contrast Light" (`chrono-high-contrast-light.json`, the default in high-contrast light), "Chrono High Contrast" (`chrono-high-contrast.json`, the default in high-contrast dark), "Classic Light" (`classic-light.json`) and "Classic Dark" (`classic-dark.json`). A theme whose file is gone or broken gives the default one. Whether selected
      text has a text color of its own is chosen in the Theme Editor; an imported settings file still brings that choice. Restore Defaults of this page leaves it alone.
      Below them the group "Text area font" (the owner, decision 596) sets the font of the text area: "Font family" (the fonts on this computer, read anew at every
      opening), with the tick box "Only monospaced" beside it, "Font size" (the same number field as Font size in the Theme Editor), "Line spacing"
      (a plain value 0 to 20, steps of 1, without a unit behind it) and "Allow themes to override these settings"; at first Cascadia Mono, 10, 0 and
      ticked. The list of fonts has one entry for each font: not one for each maker ("[urw]"), each weight or width whose font is there too (Light, Medium,
      SemiBold, Text, Condensed and the like), Cascadia with "NF" or "PL", or each region of the fonts for Chinese, Japanese and Korean (the one of the
      computer's language, else JP); fonts without Latin letters and fonts of signs and icons are left out, and so is a font whose name is that of
      another font in the list with the name of a writing system behind it (IBM Plex Sans Thai Looped, Noto Serif Bengali; "CJK", alone or with a
      region, counts as one: Noto Sans Mono CJK JP), or with "Display" (Noto Sans Display): the font in the list covers it. A font of its own, as
      Nimbus Sans Narrow, Noto Mono or P052, keeps
      its entry. "Only monospaced" (ticked at first) shows only the fonts whose letters are all equally wide; it is one setting with the box beside Font in the
      Theme Editor, kept at once, with the settings, and Restore Defaults ticks it. The font in use always stays in the list, also when it isn't monospaced or the
      list would leave it out, and with "(not on this computer)" when it is missing. Closed the list is 180 px wide and open 300 px, also Font in the Theme
      Editor; a longer name is cut off (the owner, 17 December 2026). Ticked, a theme's own font, size and line spacing win, and where a theme has none these are used:
      Font family, Font size and Line spacing are each gray, showing the theme's value, where the theme in use sets that value itself at its normal text
      (a font only when the computer has it, because otherwise this font is used), and the others stay free; this follows at once on ticking or
      unticking and on a change of theme (the owner, 18 December 2026). Not
      ticked, all three are free, every part of every theme uses these three, and the Theme Editor shows Font family, Font size and Line spacing gray
      with the values in use; bold, italic, underline and the colors stay the theme's, and the theme files are not
      changed. A change shows in every tab at once, and Cancel brings back what was there; the zoom works on top of the size. The four are kept
      with the settings, go with Export and Import, and Restore Defaults brings back the first values. Printing
      keeps its own fonts for the Header and Footer; the text on paper follows the screen (the owner, 17 December 2026).
      Under it, the group "Text area scaling": the same slider as User-interface scaling on the page General, identical in look, length (the
      width of its group), tick marks above and keys, with its value at the right edge (the owner, 17 December 2026), from −9 to +9 points in steps of 1, minus left and plus right, with a tick mark at every
      stop and a larger one at 0 in the middle, and at its right the value with sign and unit: "+2 points", "0 points", "−3 points". The number is added to the
      font size of every part of the text. It is one level for every tab and both text areas at once, also a new, moved or cloned tab; it is not a font size, so a
      theme's own size never overrules it. View › Zoom › Zoom In and Zoom Out move it one step, up to +9 and down to −9, and Restore Default Zoom sets it to +1, the level it starts with,
      through the menu, their keys (Ctrl+Num+, Ctrl+Num-, Ctrl+Num/ or what the user assigns in Keyboard Shortcuts) and Ctrl with the mouse wheel; these keep it
      at once, and an open Preferences window follows. The slider shows its level in every tab at once, and Cancel brings back what was there. The level is kept with
      the settings and comes back at the next start, goes with Export and Import, and Restore Defaults and a factory reset give +1 (the owner, 17 December 2026,
      decision 204, and 18 December 2026, decision 242).
   3. Caret and lines. Caret: the width 0, 1 (the default), 2 or 3 pixels, Block or Block after; Blink (on), from 50 to
      2500 ms in steps of 50 (600). Current line: Highlight it (on) shows the background and the border that the theme gives it; Width of the frame, 1 to 6 px
      (1), is gray while there is no border to see: the theme has none for that line, or Highlight it is off (decisions 698, 703). Word wrap: Wrap long lines in every new tab (off), also in each file that is opened; wrapped lines start at the left (Default), at the indent (Aligned, the
      default) or one indent further (Indented).
   4. Margins. Line numbers (on), in the theme's colors, as large as the text: with "Dynamic width" (the default) as many
      digits as the largest line number on the screen has, at least 3; with "Constant width" as many as the file's last line
      number has, at least 4; and 8 pixels extra. Vertical edge: a line at each of the columns typed, separated by spaces
      (none by default); or, instead, the background beyond the first of them in the edge's color. Space around the text:
      left and right 0 to 30 px (0), and a border of 0 to 30 px (2) in the window's own background. Pixels here do not
      follow the UI scaling, as the text does not. Folding: the signs Simple, Arrow, Circle, Box (the default) or None. Distraction free: the empty part at each side, 1/3 to 1/9 of the width (1/4).
   5. Special characters, for the symbols of View › Show Symbol. Line endings: as a symbol (the default) or as plain text, own color (off). Non-printing characters: abbreviation (the default) or code point,
      own color (off), the same for control characters and Unicode line ends (off). On a page that is grey as a whole Restore Defaults is grey too.
   6. In a group with labelled fields under one another the labels stand at the left and the fields start at the same
      place, whatever the language of the program (the owner, decision 77).
   7. The mouse wheel scrolls the page; it changes a number or a list only when that has the keyboard.
   8. Settings › Theme Editor... (the last of the menu, no default key) opens a window of its own in which themes are changed; on the page Theme one is only
      chosen (the owner, 15 December 2026). Someone who never heard of styles can use it: click what you see, choose a color.
      1. It stays above the main window, which stays usable, and keeps its size and place. Right of the search field, level with it and always in view, stand "Theme:",
         the list of every theme with "(in use now)" behind the one in use, with which it starts, and three small buttons with hints: New (+), Rename (pencil) and
         Delete (x) (the owner, 15 December 2026). Another theme keeps the language and the part that were chosen. The sidebar has "All languages" and then the languages in
         alphabetical order. The search above it finds a language by its name and by the names of its parts in the theme that is edited, the plain ones and those of the
         theme file, never by the words of a sample. Languages whose own name has the words go first. A language found by a part opens with that part chosen. The languages have their names of the Language menu; the search finds those of the theme file too. It opens at the language of the current tab, or at All languages.
      2. The page of a language has, under the sentence "Click on what you want to change" in the same frame, a short sample text of our own, not to be changed, in the theme that is edited, at the size of the text area without its zoom. A
         click chooses the part under the mouse: everything of that part gets a frame, and what is under the mouse a thin one, with its name as a hint. Line numbers,
         selected words, the caret (with a few pixels beside it) and the line with the caret are parts too; any other empty place is "Normal text". With the keyboard
         the arrow keys, Home and End move the caret, and the part at the caret is chosen. It opens with the comments chosen. Every language has a
         sample; a part that it can't show naturally stands in the dropdown only. A sample of a language with numbers has one of 4 or 5 digits, unless its numbers have another form. Every part that a sample shows, and that number, is in view at the first width of the window. HTML around a script, PHP or ASP can't be chosen there; its hint says "This belongs to HTML".
         The parts have plain names, never two the same in one language; the name in the theme file is the hint in the dropdown.
      3. Under it the part: text color and background color, font, size (1 to 99),
         bold, italic and underline. Every color of every part, Normal text too, has a tick box of its own, apart from all others, and a button that opens the color window, with the code of the color in Noto Sans Mono.
         On: the color chosen. Off: that of the layer above (item 17), or what is there without it (item 18, Colouring). Only the colors that are on are saved: a color that was switched off comes back when its
         box is ticked again until the theme is saved, and not after that. The button
         shows the code and right of it a circle of 20 px with a thin edge, which follow the UI scaling, so in the whole program. While a color is off the button is grey and
         shows the color that the part really has now, at once when that changes; switched on, it starts with that one, so ticking alone changes nothing on screen (the owner, 18 December 2026). Where that isn't one color, as for the
         letters of selected text, it is empty. On the page of a language a small gray text to the right of each of the two colors says where that one comes from while it is off: "From Comments in All languages",
         "From Normal text in All languages" or "From the standard colors of Chrono Text". "Border color:" stands below "Background color:" at the current line, matching brackets, the same word elsewhere, matching tags, search results and the mark styles 1 to 5: ticked gives a frame in that color, beside or without the background, in the text area, the sample and the document map (decision 699). At the first size of the window, 854 x 794, no page needs a scroll bar. What a part can never have is not shown: a part without a font has no font,
         size, bold, italic and underline (the owner, 15 December 2026). Grey is what another setting or a damaged theme switches off. The box of the text color of
         selected text (off) counts for every theme, and stays when another theme is used; with a theme that gives selected text a color of its own, such as Chrono High Contrast, it is on, and switching it off there changes that theme. Font family and Font size, labelled as in Preferences, have a tick box in front of the field like the colors, at every part, and so has Line spacing at Normal text (the owner, 24 December 2026). Unticked, the field is grey and shows the value of normal text, the value it gets when ticked; at Normal text itself that is the value of Preferences › Text area › Theme, which the text then uses, and so does every part that follows normal text. Normal text on the page of a language has boxes of its own, off at first, which count for that language only. In a changed copy of a shipped theme it stays unticked, also after an update of that theme; ticked, the part has a value of its own, which ticking starts from what was shown grey. The theme file has no value for what is unticked; any value read is ticked, also one equal to that of normal text (the owner, 18 December 2026). MS-DOS Style shows its own font, Lucida Console at 10 points, while unticked. A font that is missing stays in the list with "(not on this computer)"; the text then uses
         the font of Preferences › Text area › Theme, and the theme keeps the name, and its box stays ticked. The list of fonts is that of Preferences, with the same tick box "Only monospaced" beside it. Font size, in Preferences as here, is a plain number field of 4 to 72 points with "points" behind it, the limits of the
         size on the Printing page (the owner, 18 December 2026): up raises the size, and every change, typed or stepped, shows in the text at once. A size of a
         theme or of Preferences outside 4 to 72 is used as the nearest limit, and the field shows that size; the theme file stays as it is. Every opening of the Theme Editor and of Preferences looks which fonts are on the computer: one that was installed while the
         program runs works at once, in the lists, the sample and the text. On the page of a language every part of the whole text area stands too, with a tick box that is
         off at first and shows the value of All languages in gray; ticked, it counts for this language only (the owner, decision 156). Not there: the standard colors, "One value for all styles", the tabs and line spacing.
         Line spacing stands under Font size, a plain value 0 to 20 in steps of 1 without a unit behind it, only at Normal text of "All languages": it counts for the whole text in every language, not on
         paper. It is the number of pixels added to every line at the normal zoom, divided above and below the letters with an odd pixel below, so every step changes the
         line; zooming the text scales them in proportion to the text, rounded to whole pixels (4 at 11 points are 8 at 22 points); the signs in the margins keep the size of the letters. The theme file keeps it as
         `lineSpacing` at the style of normal text; without it, or with a value outside 0 to 20, its box is off and Preferences decides. A `lineHeight` of before, in a theme or in the settings, is not read (the owner, 18 December 2026).
      4. When the text or background color of Normal text changes, every part whose box is off and that has its color from there changes along. A part whose box is on
         stays as it is, also when it had the same color.
      5. Above the frame with the look of the part stands a dropdown with every part, with its plain name: first those the sample shows, in the order of their first place in it, with the line numbers, the line with the caret, the selected text and the caret behind them, then a
         line, then the others in the order of the theme file; without others there is no line. The name in the theme file is the hint of an item. The dropdown and the sample follow
         each other: a click in the sample sets the dropdown, and a choice in the dropdown gives the part its frame and scrolls to its first place when that is out of view.
         It is the same on the page All languages, where parts of later steps are grey (the owner, 16 December 2026).
         Every sample but that of the search results looks as the text area does: line numbers, the bookmark margin with a bookmark, the four colors of changed lines, the
         fold margin where the language can fold, with the block at the caret lit, indent guides, a lit pair of brackets and a bracket without a partner. The fold signs have
         the style of Preferences, or boxes when that is None. All languages also shows a folded block, the arrows at hidden lines, the signs for spaces, tabs, line ends and
         wrapped lines, the vertical edge, text selected at more places, every mark, the same word, a match while searching, links, matching tags, the Auto-Completion list,
         the parameter box and text of an input method, each with words that say what it shows. Its first three lines show the 19 standard colors. It shows everything, whatever is switched off in Preferences,
         in the colors as they are being edited. A click anywhere, also in a margin, only chooses that part: it never folds, sets a bookmark or opens a link.
         In the margin of the fold signs a click on a sign chooses the signs, and anywhere else that margin. The bar of the changed lines looks as narrow as in the text area, but for the mouse and
         its frame it is 2 px wider at both sides (8 px at 100%), except where a bookmark or a fold sign stands.
         The margin of the fold signs has one color, "Background color". The theme file has two for it: the color chosen goes into both, and off gives the whole margin the color of the layer above (item 17). A theme with two
         different colors keeps its pattern until another color is chosen.
         The sample of All languages is as high as the page has room for, at least 6 lines and at most its whole text, and has a scroll bar of its own, always visible, with half a line at its lower edge; a higher
         window makes it higher, and it keeps its height whichever part is chosen. So this page needs no scroll bar either at the first size of the window.
      6. Under All languages: Normal text, below it in the dropdown the 19 standard colors, each with a text and a background color that every language follows, then the global styles; and "One value for all styles", seven tick boxes (all off) in two columns below the fields, one setting for all themes. The values are those of the
         style "Global override". They replace those of normal text and of every style of a language, never those of the line numbers, the selection, the caret and the
         other global styles; a color that is off there gives every style the color of normal text. What they replace is grey on the pages, with a sentence that says why.
      7. Every change shows at once in the sample and in every open tab. While the window is open the tabs show the theme that is edited, also when another one is in
         use or is chosen; the page Theme then says so. When it closes they show the theme in use again.
      8. The buttons are those of the Preferences window: OK, Apply and Cancel. Apply writes the whole theme, the window stays, and it is grey without changes. OK writes it and closes; without changes it only closes. Changes go to the user's own copy of the theme, a file in `themes` in the folder
         of the settings; the shipped themes never change. The copy holds only what the user changed; without any change left it goes. A crash
         or a full disk leaves the old file. When it can't be written, a message names it, nothing is saved, and the window stays with the changes, after OK too.
      9. Cancel, Esc and the X of the window undo everything since the last Apply and close. With unsaved changes they ask first: Save, Discard or Cancel. So do choosing
         another theme to edit and leaving the program. Delete All Settings asks it only for a theme of the user's own, because that one stays.
      10. Restore Defaults is for a shipped theme that the user changed, after a question that names it; it shows at once, and the copy goes at OK or Apply. Else it is grey.
      11. A damaged theme file of the user is never written over: the page says so with its name, everything is grey, and only Restore Defaults works, when it is a shipped theme. A part that
          the theme has no style for can be chosen; instead of its fields a sentence says so.
      12. New asks for a name, and proposes the name of the theme with a number. Below the name is the choice between "New theme", chosen at first, and "A copy of" the theme in the window; below that
          "For:" with "Dark mode" and "Light mode", at first the mode of the theme in the window. A copy keeps the mode of its original, so "For:" is grey then; back at "New theme" the user's own choice of the mode comes back. A name that is empty, is no file name, is too long, or is in use
          already (whatever its case) gets a sentence that says why, and the window stays. A "New theme" has every box off, in All languages and in every language, so it looks as Chrono Text's own standard colors; its file holds nothing but its mode and what
          the format needs. Changes that are not saved are asked about first, as before another theme from the list, and Cancel makes no theme. A copy has the theme as the window shows it, with the changes
          that are not saved yet; the old one stays as it was saved. The new
          theme is the one that is edited then, and is not put in use: under the row with the list stands "To use this theme, choose it in Preferences > Text area > Theme."
      13. Rename and Delete are for a theme of the user's own, damaged or not; for a shipped theme they are grey, with a hint that says why. Rename follows the rules for
          names of New. A renamed theme stays in use when it was, and keeps its unsaved changes. Delete asks first, with the name of the theme. A mode that used it has
          its default theme again, which the question says. The theme in use is edited then.
      14. "Import..." takes one or more theme files, of Chrono Text (.json), in the reference program's format (.xml) or of VS Code (.json, .jsonc), which are converted (items 17 and 17.5). The name of the file is the name of the theme. Is there a theme with that name, of the user or of the program, then one window says so and has
          a field "Name:" and the buttons Overwrite, Rename and Cancel (decision 701), wherever themes are imported. Rename can be used once the name is new and not empty, Overwrite only while a theme has it; Enter never overwrites; Cancel leaves that theme out. Overwriting a shipped theme makes a changed copy, and Restore Defaults brings it back. An imported theme is the one that is edited then, the last one of several,
          after the question about unsaved changes, with the same sentence under the row. It isn't saved before Apply or OK; while imported themes wait, New and Delete ask about them first, as another theme from the list does. A file that can't be read or is no theme is not
          imported, and a message names it. A theme holds only colors, fonts and words: it can make nothing run or open.
      15. "Export..." writes the theme as the window shows it, with the changes that are not saved yet, to a file. First a small window "Export Theme" asks "Export this theme for:", with one choice of three: Chrono Text, chosen at first every time, the reference program by its real name, and VS Code,
          and the buttons Export... and Cancel (decision 727). Then the window for saving opens with only that kind and with the right end of the file name: "Chrono Text theme (*.json)", "<real name> theme (*.xml)" or "VS Code theme (*.json)" (item 17.5). Cancel in either window writes nothing.
          In the XML kind every part of every language has its colors, whatever layer they come from. Markdown, Dart, Zig and F# are in it only when the theme has something of its own for them, such as a color or bold.
          An exported JSON theme is always whole, also a changed copy, so it looks the same on another computer. A damaged theme can't be exported or saved as new.
      16. A theme that comes or goes is at once in the lists of the page Theme and of this window.
      17. Grey in the list: global styles that Chrono Text doesn't use: the messages of Find, the current tab and the other tabs, which have the colors of the UI theme.
8. Settings › Keyboard Shortcuts... (right below Preferences..., no default key) opens a window of its own, "Chrono Text - Keyboard Shortcuts", made as the Preferences window (decision 137):
   search field, sections, page, Restore Defaults, OK, Cancel and Apply, above the main window and usable beside it. Its size and place are its own. It opens at the page
   that was open last, the first time at File. It can be open together with Preferences: each has its own search, its own Apply and its own question ("Save the changes you made in
   Keyboard Shortcuts?"), also when the program is left. Preferences has no shortcuts. Delete All Settings asks about unsaved changes in this window first.
   It has every working command with its keys, in the sections File, Edit, Search, View, Encoding,
   Language (the commands of that menu), Text area, Settings, Other and Custom (see Custom texts). A section without
   commands is left out, except Custom.
   Settings has the groups "Settings menu" and "Settings windows" (Search settings: F3 and Ctrl+F; Previous section:
   PgUp; Next section: PgDn); Other has the menu Help, the UI scaling and every later menu without a sub-section. Only a
   section with more groups has headings. × removes a key at once; + asks for a key and adds it (8.6). The menu shows a command's first key. Every change works at once.
   1. The commands of the group "Settings windows" work only in Preferences, Keyboard Shortcuts and the Theme Editor, a change at once in each that is open. Those of the UI scaling work in
      Preferences, in Keyboard Shortcuts (kept at once there, as in the main window) and in the main window,
      all others only in the main window: a key may stand in both. Two commands of the same window never share a key. A key in use there, in whichever section, is given
      to another command only after the question of 8.9.
   2. Reserved: keys that type text, and Alt with the underlined letter of a menu. For the group "Settings windows" and the
      UI scaling: the keys those windows and their fields need (Esc, Enter, Tab, Space, the arrows, Home, End, Del and Backspace, also with
      Shift, Ctrl or Alt; F4; what edits a text field, such as Ctrl+C) and keys that type text. Such a key given to the
      UI scaling before works in the main window only.
   3. Undo, Redo, Delete and Select All are one command each, with the keys of the menu and of the text area.
   4. Only keys that differ from the default are kept. A default never takes a key the user gave to another command.
   5. Restore Defaults works on all pages at once. It asks one question, "Restore Keyboard shortcuts", and then gives every command its default keys, without questions about keys of others. The
      first three custom texts come back with their keys. The user's own texts and the saved macros keep their keys, unless a default key needs one. The button is grey only when everything on
      all pages is default, the same on every page and while searching.
   6. + opens the window "Press the new key". It shows the keys as they are pressed: one key, or two in a row; a third starts again as the first. OK is always needed. Esc
      and Cancel change nothing, so Esc is never assigned. Enter is a key itself as the very first press; once a key stands there it means OK. The window says what is in
      the way of the keys. OK is grey for a reserved key and for a key the command has already. With any other key that is in use, OK works and the question of 8.9 follows: also when
      the first of two keys is the key of a command, and when one key is the first of other shortcuts (the window names three of them, and how many more there are).
   7. Two keys in a row, such as Ctrl+K, Ctrl+T, are a shortcut for every command in this window; never more than two. The rules of a single key count for the first one;
      the second can be any key but Esc. Only Search › Mark... has two keys by default (Ctrl+M, Ctrl+M). A key is never a shortcut itself and the first key of another one in the same window.
      A digit or sign of the number pad is a key of its own: Ctrl+Num+ runs only the command that has Ctrl+Num+, never that of Ctrl++ on the main row, and the other
      way round, also as the second of two keys; without Ctrl or Alt it types. Wherever a key is shown (menus, Keyboard Shortcuts, the window that asks for a key, Save
      Macro, Edit Macros, the tooltips of the toolbar) it has one name: Ctrl+Num+, Ctrl+Num-, Ctrl+Num/, Ctrl+Num1; a "+" after a key always means "together with". The
      settings file keeps Qt's way of writing (Ctrl+Num++), so files of earlier versions still read (the owner, 17 December 2026).
   8. After the first key the status bar of the main window says "Ctrl+K was pressed. Waiting for the second key...", without a time limit. The next key does nothing
      else and types nothing. When the two are no shortcut, the status bar says "Ctrl+K, Ctrl+Z is no shortcut" for 5 seconds. Esc, a click, another window or another tab
      ends the waiting. A key that is held down counts once. Two keys work wherever a single shortcut of the command does. A key that starts no shortcut never waits.
   9. A key that is in use is given away after one question, in every window that asks for a key. It is as wide as its longest line, has the orange warning triangle, and names every action that loses its key, a
      command with its menu. OK takes the keys away there; Cancel, its default, changes nothing. It counts when the window behind it is applied.
      1. The same key: "This key has already been assigned to "File > Print..."!" and on the next line "Are you sure you want to re-assign it to "Temp"?".
      2. Another key, because the first of two is in use or one key starts a single shortcut: the same, with that key in place of "This key".
      3. More shortcuts that start with the key: "Multiple keys that start with Ctrl+M have been assigned to", each action with its key on a line of its own, and "Are you sure you want to re-assign
         Ctrl+M to ...?". A list of more than ten lines scrolls.
      4. The text is at most 560 px wide at 100%. A name that doesn't fit behind the words then stands on a line of its own, and a longer one wraps. There is no empty
         place at the right, also not with a list, and the scroll bar of a long list stands beside the names.
   10. In the window that asks for a key, the line that says what is in the way is bold: orange, as the warning triangle, when OK can take the key away, and red when the
      keys can't be used (OK is gray). In the light look the orange is darker, so that it reads well. A command is named with its menu, as in the question: "File > Print...". The
      colors follow a change of light and dark while the window is open, and a long name wraps.
9. A search field stands at the top left of the window, above the sidebar and as wide as it, always visible. The page of
   a section, and "Nothing found", start level with its top. While
   empty it shows a grey magnifying glass and "Search..." inside it.
   Typing leaves only the sections with a match in the sidebar, opens the first of them, or the first whose name or a text on it is
   exactly what is typed, and scrolls its first match into view; a sub-section that matches keeps its main section above it. It searches the names of the sections, headings,
   labels, buttons, round buttons, tick boxes and the items of dropdowns and lists, in the language shown and whatever the case,
   not what the user typed in a field, the examples or the percentage. Matching words get a coloured background, a
   dropdown or list with a matching item a coloured outline. Grey settings are found too, and the pages of Text area and Editing also by the
   names of the reference program's pages that hold their settings. The window Keyboard Shortcuts has the same field: a command is found by its name and by any of
   its keys, a custom text by its text; a command with exactly the typed key is scrolled into view first. Without a match the page is empty with
   the grey text "Nothing found", and Restore Defaults is grey (not in Keyboard Shortcuts, 8.5). Emptying the field brings every section back; the open
   one stays open. Searching changes no setting and loses no unsaved change. Esc empties the field; in an empty field
   it is Cancel.
10. The Preferences window works with the keyboard alone.
   1. The search field and the sidebar are one: the sidebar never takes the keyboard. The cursor is in the search field when
      the window opens, after a click on a section, and after Previous section and Next section (PgUp and PgDn), which
      work from everywhere in the window, but for the fields of 4. A click in a field of the page moves the cursor there.
   2. In the search field, typing searches, and Up, Down, PgUp and PgDn move the blue bar of the sidebar. Left, Right, Home,
      End, Del and Backspace belong to the text in the field. At the first and the last section nothing more happens.
   3. The text in the field and the place of the cursor stay when the section changes. The blue bar looks the same whether
      the field has the cursor or not. Search settings (F3, Ctrl+F) goes to the field from everywhere, with its text
      selected, and never changes the section.
   4. A dropdown, a number field, and a list or table on the page keep PgUp and PgDn: a list scrolls by a page, and at its end nothing
      happens. Other keys of these commands work from there too.
   5. This holds for every window with such a sidebar: Preferences, Keyboard Shortcuts and the Theme Editor. When a search finds
      nothing, Previous and Next section only bring the cursor back to the field.
   6. The keys of the UI scaling do what the slider does: Apply becomes active, and Discard puts the scale back. Pressed
      in the main window, they keep the new scale at once.
   7. Tab goes from the search field to the fields of the open section as they stand on the screen, and the
      buttons at the bottom; Shift+Tab goes back.
11. Editing, after Text area: what typing, selecting and copying do. Its sub-sections are Typing
   and selecting, Indentation and Auto-Completion; Editing itself has no page. The rules of item 7 for grey and indented settings,
   labelled fields and the mouse wheel hold here too. A change works in every open tab at once and never changes a text.
   1. Typing and selecting. Ctrl+click adds a caret (on); off, it is a plain click. A column selection becomes several carets
      (on); off, the keys that would do so leave one caret. The caret may go past the end of a line (off). Scroll past the last line (on).
      Copy or cut the whole line when nothing is selected (on): Paste puts such a line above the line of the caret, as a
      line of its own. Keep the selection on a right click (off); off, a right click outside it moves the caret. Drag
      selected text with the mouse (on). Extra characters that count as part of a word (none): signs of ASCII only. Keep control characters out when typing (on): off,
      Ctrl with a letter that is no command's key types that control character. Inserted date and time: Time before date (on),
      and the own format (yyyy-MM-dd HH:mm:ss). Select between two characters: the opening "(" and the closing character ")",
      and Across lines (off). Fold commands: Fold and unfold with the same command (off).
   2. Indentation. Tabs: indent with a tab (the default) or spaces, the size 1 to 99 (4), and whether Backspace removes a whole
      indent (off). Per language: a list of the languages, in which each uses the general values or its own; Python and YAML
      start with their own 4 spaces, as `langs.xml` gives them. Behind the name of a language with its own values stands what
      they are: "Python (spaces, 4)". The list reaches down to the bottom of the Per language group, never shorter than the
      values beside it, and scrolls on its own: the page gets a vertical scroll bar only when those values don't fit. It is
      at least 150 pixels wide. Automatic indent: None, Basic or Advanced (the default).
   3. Auto-Completion. While typing: Suggest words (on) with Functions, Words or Both (Both) and From character 1 to 9 (1), both grey while it is off; Ignore numbers
      (on), Short list (off), Insert with Tab (on), Insert with Enter (on), which also hold for the commands of the menu; Show a function's parameters (on). Close
      automatically, all off: ( [ { " ' and html/xml tags, and three matched pairs, each with two fields for one character, in the columns Open and Close.
   4. Columns and several carets keep working with every combination of these settings.
12. Search, between Files and Regional Formats. Its changes work at once.
   1. Find: start with the selected text (on); with no selection, start with the word at the caret (on); start with at most
      1024 characters (1 to 9999); search only in a selection from 1024 characters (1 to 9999); a monospaced font in the
      fields of Find (off); highlight all matches while Find is open (on). Ask before Replace All in All Opened Documents (on).
      Replace stays at the replaced text and doesn't look for the next match (off). Allow searching backward with a regular expression (off).
      How many texts "Find what" and "Replace with" remember, 0 to 30 (10). The same for Filters and Folder.
   2. Find in Files: start in the folder of the current file (off); search the saved file, not the open tab (off); one result per line (on); keep Find open after it (off).
   3. Search on Internet, which Edit › On Selection uses: DuckDuckGo, Google (the default), Yahoo!, Stack Overflow, or an own address with $(CURRENT_WORD) for the words; the address is grey without that choice.
   4. Sounds, last on the page: see "The system tray and the sounds".
13. Window, between Editing and Files, with the sub-sections Toolbar and menus, Tabs, and Multi-instance; Window itself has no page. The rules of
   item 7 hold here too, and a change works at once, also on the open tabs.
   1. Tabs. The active tab: a colored bar on it (on); another color for the other tabs (on); off, all tabs look as the active one.
      Buttons: the close button (on), the pin button (on), Show buttons on inactive tabs (off). A button that is off takes no room.
      Closing: a double click closes a tab (off), when both clicks were on that tab; closing the last tab leaves the program (off). Both ask
      about unsaved text as Close does. The program is left after every command to close that leaves no tab, also when the only tab
      was an empty new one; Cancel stays. It is not left when an opened file takes the place of the empty tab, or after No to "Keep non
      existing file". The other set of state icons (off). The rest of Tab bar, Only the pin of pinned tabs, Ctrl+Tab and Preview: see "The tabs" below. Preview, At the document map: see "Document List and Document Map".
   2. Toolbar and menus. Show the status bar (on), and under it the six boxes of its right click menu, always the same in both places: a
      box ticked in that menu is kept at once; one ticked here shows at once, is kept with Apply or OK, and Cancel takes it back. While the status bar is hidden they are
      grey, and a message brings it back for as long as the message shows, without moving the text. Only the file name in the title bar (off). Toolbar: see "The toolbar" below. Menu bar
      and Side panels: see "The menu bar and the panels at the start".
   3. Multi-instance, after Tabs: the groups More than one instance (see "More than one instance") and System tray (see "The system tray
      and the sounds"). They keep their saved settings, and the search of Preferences finds them on this page.
14. Files, between Window and Search, with the sub-sections Startup, Opening and saving, New files, Backup, Recent files, Large files and File types; Files
   itself has no page. The rules of item 7 hold here too. Backup, Large files and Dropping a folder: see "Backup, large files and dropped files" below. File types and Keep the settings in another folder: see "File types and the folder of the settings" below.
   1. Startup. Reopen the files of last time (on); under it Restore unsaved changes too (on) and Also show files that can't be reached (off), both
      grey without it. Always open a new file too (off): it becomes the current tab; an empty new tab that came back is used for it. Keep a copy of the
      unsaved changes every 1 to 300 seconds (7). The folder of the copies is shown ("Copies are kept in:"), with a button that opens it in the file manager; it can't be changed
      here.
      1. No unsaved text is ever lost by these settings. The copies are written while the program runs, whatever the settings. With one of the first
         two off, leaving the program asks about every tab with unsaved changes as Close All does, also when the desktop asks its programs at log out;
         Cancel keeps the program open and stops the log out. The copies go only after the answers. After a crash every unsaved text comes back, also
         with both off.
      2. Reopen off: the next start shows one new tab. Reopen on and Restore off: the saved files come back, as they are on disk.
      3. Off, a file of last time that is gone asks "Keep non existing file" as always. Shown as a file that can't be reached, its tab is empty and
         read-only, asks nothing, and reads the file as soon as it is there again, at the place it had.
   2. Opening and saving. Open and Save start in the folder of the current file (the default), the last used folder, or a folder given; when that does not
      exist, as by default. Save As of a file follows it too. Changed by another program: watch the current file (the default), all open files (when the window
      gets the focus, one question at a time, and then back to the tab the user was in), or none; Reload without asking (off), never for a tab with
      unsaved changes or a deleted file; Go to the last line after it (off). Detect the encoding (on); off, a BOM, a declaration and valid UTF-8
      still count, and anything else is ANSI. Save As starts with All types (off), see Documents, item 3a. Ask before Save All (on). Follow symbolic links in Folder as Workspace (off), see there. Extension of session files (empty): a file with it opens as a session, see Sessions. Grey: the extension of workspace files.
   3. New files. Line ending (Unix), encoding (UTF-8) and language (Normal Text) of new tabs, not of open ones. Saved under a name that tells no
      language, the file keeps it. The first line becomes the tab's name (off): for new files until they are saved, at most 60 characters,
      also as the name Save As starts with; without text in the first line it is "new <n>". Open ANSI files as UTF-8 (on): off, a file with only
      plain ASCII opens as ANSI.
   4. Recent files. At most 0 to 30 (10), at once in the File menu; a lower number forgets files only at Apply or OK, and Cancel brings the number back. In a submenu (off): "Recent Files", with the files and
      their commands, which keep their keys. Show only the name, the full path (the default), or at most 1 to 259 characters (60): the path loses its
      beginning, "...folder/notes.txt"; a file name that just fits stands alone, and of a longer one the middle gives way; at least its first character stays. Check at the start
      whether they exist (off): those that don't are forgotten.
15. Languages, after Regional Formats. Its changes work at once.
   1. The Language menu shows: a list of the languages with tick boxes (all on), with the buttons All and None. The list fills the height of the
      page, and only the list scrolls. A language that is off only leaves
      the menu, also the one the status bar opens, and the file types of Open and Save As: its files are still recognised and coloured, and its key still works. Normal Text can't be switched
      off. A letter without languages disappears. The list works with the keyboard alone: letters go to a language, Space ticks it. The
      search of Preferences finds a language and brings it into view.
   2. Compact (on): a submenu for each letter. Off: all languages in one list, in the same order. A Language menu higher than the screen scrolls.
   3. Backslash is an escape character in SQL (on): a quote after a backslash doesn't end the string.
   4. Beside the list stand the fields of one language, under its name. A click on a name in the list chooses the language; a click on a tick box only switches that. The
      page opens at the language of the current tab.
      1. Extensions of the language, to read, and Your own extensions: separated by spaces, commas or semicolons; an asterisk is dropped, and of one with a dot inside the last part counts (`html.erb` is `erb`). The own ones come before those of
         all languages. They count at once, also for open tabs whose language the user didn't choose, and in the file types of Open and Save As; Cancel takes them back. When another language has the
         same own extension, a sentence names it, and the language where it was added last wins.
      2. Kind of keyword, with the plain names of the Theme Editor; Keywords of the language, to read; and Your own keywords, separated by spaces or lines. They show in the tabs at once.
         Where a language makes no difference between capitals and small letters, neither do the own keywords. A language whose keywords can't be added to has no such fields.
      3. They are settings of the program: they count with every theme, beside those in the theme file. Restore Defaults empties them for all languages, after a question that says so
         when there are any. The search of Preferences finds the page by the names of the fields.
16. Printing, after Languages: see Printing for what they do.
      1. Pages: Print line numbers (on), A form feed starts a new page (off). Colors: As on screen, Inverted, Black on white, No background color (the one at first). Margins: Left, Top, Right and Bottom in mm (0).
      2. Header and Footer, each: Left, Middle and Right (empty), Font (Noto Sans Mono), Size (9 points), Bold and Italic. Insert puts the chosen variable in the field of the two that had the keyboard last, at the caret.
17. "Import..." and "Export..." stand below the list of sections on every page of this window and of Keyboard Shortcuts, together as wide as the list, and start
   with the part of that window. See Import and Export.

### Import and Export (the File menu, Preferences, Keyboard Shortcuts and the Theme Editor; decisions 705 to 711 and 722)

One import and one export, the same in every Chrono program; they come from the shared library.

1. The file. An export writes one file, "Chrono Text 2026-12-25.json", with every part that is ticked: Settings, User-interface theme, Editor themes and Keyboard shortcuts. The settings and shortcuts stand
   under the name of their program, so one file can hold several Chrono programs; the UI theme is shared, and the last one counts; the editor themes stand by name.
   1. Settings: every setting of Preferences: those of every section, own keywords and extensions, what the Find window and the Column Editor remember of their choices, the
      values for all styles, and the names of the themes in use. Not in it: shortcuts, custom texts, themes, open tabs and their texts, recent files, the last searches, the places of windows and the
      folders used last.
   2. Keyboard shortcuts: the commands whose keys differ from the default, each with a list of keys (empty: no key), and every custom text with its keys. A command is found again in another language and
      in a later version. Every macro is in it too, with its name, keys, steps and submenu; a step that is a custom text holds the text itself.
   3. Editor themes: all own and changed themes, not only those in use, each as a whole. User-interface theme: the colors of Custom.
   4. Files of every earlier version still count with all that is in them, and so does every other kind that could be imported: a theme file, one in the reference program's format, one of VS Code, and the shortcuts files of 7 and 9.
   5. A file holds values only: nothing in it can make the program run or open something, and a theme gets no other place than the folder of the themes.
2. Import, for every file whatever kind it is. The program recognizes it by what is in it, never by its name. The title bar names the file with its extension, without its folder: "Import - dark_modern.json" (decision 719); the messages have the title "Import". The first line says what it is, such as "This file was made by Chrono Text. You can import these parts:" or "This is a theme for VS Code. You can
   import these parts:" (a theme in the format of the reference program is called by the real name of that program, in every language), with a tick box for each part below it, and the buttons Import and Cancel.
   1. A part shows only when the file holds it, Chrono Text has it, and it is meant for Chrono Text; one that doesn't fit isn't there at all. Settings and shortcuts are only for the program that made them, the UI theme and editor themes for every one that has them. A line says
      what can't be used, such as "Its settings and keyboard shortcuts can't be used in Chrono Text." When nothing fits, only that message comes. A file that can't be read, is damaged or has nothing for Chrono Text gives a message and changes nothing.
   2. Ticked at first: from File › Import... everything; from the button in a window only the part of that window (Preferences: Settings; "Import Theme...": User-interface theme; Theme Editor: Editor themes; Keyboard Shortcuts: Keyboard shortcuts). When the file holds only that part, the dialog is skipped, except in Keyboard Shortcuts, where it always shows.
   3. From File › Import... the import counts at once. In a window its own part waits for Apply or OK, and Cancel with Discard puts it back; the other parts that the user ticked count at once. Unsaved changes in the windows of those parts are asked about first.
      The Theme Editor shows the imported theme, the last one of several; New and Delete ask about waiting ones first.
   4. Several files come one after another, each with its own dialog; Cancel ends the import.
      Opened with File › Import..., the dialog has a tick box "Preview" at the left on the row of its buttons, when the file holds a UI theme or an editor theme. While it is ticked, all windows show the ticked themes, also a dark one while a light one is in use; a theme that is unticked
      goes back to its former colors. It is grey while no theme is ticked. Nothing is saved before Import; unticking it, Cancel, Esc and closing the dialog bring back what was there, and Import does the same with it and without it. Off the first time, then the last choice.
      Of several editor themes it shows the one that the settings in the file choose for the mode that shows, else the first one for that mode, else the first one. Of several files each dialog shows its own. The question about a name that exists comes after Import, with the former themes.
      Below the parts it then also has the tick box "Activate theme after import", ticked each time the dialog opens and grey while no theme is ticked. Ticked: after Import the themes are in use at once, the UI theme as Custom and the editor theme in the mode that is in use after the import, also a dark one in a
      light mode and in high contrast, and before the themes that settings of the same file choose. Of several editor themes that is the one that Preview shows; one that gets another name in the question is activated with that name, one that is left out isn't. Not ticked: the themes are only added; the UI theme becomes the
      colors of Custom without choosing it, and shows at once only when Custom is in use already.
   5. Settings replace all settings; what the file doesn't have becomes the default. What this version doesn't know, or whose value isn't allowed, is skipped or gets its default, and a message says how many there were. A theme in use that isn't there: the default theme, and a sentence. When
      settings and a UI theme come together, the settings say which theme is in use, except with "Import Theme..." and with "Activate theme after import", which choose Custom.
   6. Themes are added: own themes and changes that the file doesn't have stay. One with the name of a theme that exists is asked about, as in the Theme Editor, and settings from the same file that choose it follow a new name.
   7. When a part can't be written, the others still count and a message names it; a part is taken over completely or not at all, and of the editor themes each one by itself.
3. Export: "Choose what you want to export:" with the same tick boxes, and the buttons Export... and Cancel, from File › Export..., Preferences and Keyboard Shortcuts, with the values as the windows show them, saved or not. Only parts that there are: User-interface theme when Custom has colors, Editor themes when the user made or changed one.
   Ticked at first as in 2.2. Export... opens the window for saving, "Export to...", with the name filled in. A theme file that is damaged is left out and named.
   1. When the chosen file exists, a window says what it holds and what is exported, with Overwrite, Merge, Rename and Cancel in that order. Merge replaces the ticked parts and adds those that aren't there yet: settings, shortcuts and UI theme each as a whole, editor themes one by one, by name.
      What isn't ticked, and what is of other programs, stays exactly as it was. Merge is there only for a file of a Chrono program that can be read, and is what Enter does then; Enter never overwrites. Rename goes back to the window for saving.
   2. A write that fails, such as on a full disk, gives a message and leaves the old file whole.
4. The Theme Editor has an export of its own, of the one theme it shows; only there the kinds for VS Code and for the reference program are made. It asks first for which program (Theme Editor, "Export...").
   The windows where files are chosen have the titles "Import from..." behind every import button, and "Export to..." behind every export button, that of the Theme Editor included (decision 726).
5. Delete All Settings has "Export First...", which opens the export with everything ticked and comes back to the question. Nothing is deleted before its button is pressed.
6. Keyboard shortcuts in a file:
   1. A command in the file gets the keys of the file, none when the file says so, and every other command that has one of them loses it, also as the first of two keys. Commands that aren't in the file keep their keys.
   2. The custom texts of the file are added. One that is here already isn't doubled and gets the keys of the file.
   3. The macros of the file are added as well, and no macro is ever deleted. The same one (name and steps) isn't doubled and gets the keys of the file; another one with a name that is there comes as "Name (2)", and
      in the menu a macro keeps its submenu.
   4. The keys in use are those that the window shows, also when they aren't applied yet. Cancel brings everything back.
   5. After every import of shortcuts a message says how many were taken over, then "Not taken over:" with the reasons, and "Lost their key:" with each command that lost keys to another one, or to a key
      that does nothing now, and those keys. At most 15 lines for each list, then "and 8 more"; an empty list isn't there.
   6. Three files with shortcuts come with the program (decision 722), in the folder "keyboard-shortcuts" beside it: "Chrono Text.json" (the default keys), "VS Code.json" (its default keys for the commands that both have, those of 8) and one with the real name of the reference program (its default keys
      for the commands that both have, those of the text area included). They hold nothing but shortcuts: no settings, themes, custom texts or macros. "Chrono Text.json" is an export file; the two others have the format of their own program, keybindings of VS Code and XML of the reference program, with nothing that says Chrono Text (decision 724). So the Import window says "This file has the keyboard shortcuts of ..." for them. An update takes a former file with another name away. A command without a key in a set isn't in its file, so that a set takes a key away only when it needs that key itself. They are
      imported as any other file, and every command in them is taken over: what they bring overwrites and the rest stays, also after another set. `data/keyboard-shortcuts/DIFFERENCES.md` lists what differs.
   7. Import... in Keyboard Shortcuts opens the folder with these files the first time, and later the folder last used with this button, which is remembered apart from that of the other imports. When that folder is gone, the one with the files again. An export never proposes the folder with the files by itself.
7. The shortcuts file of the reference program is taken by File › Import... and by Keyboard Shortcuts. It holds only what was changed there, so it adds: those commands get their new keys, every other command
   and the custom texts stay. It is recognized by itself, and the Import window says "This file has the keyboard shortcuts of ..." with the real name of that program, in every language (decision 723).
   Cut, Copy and Paste have two keys there in the other order (Shift+Del is the first of Cut): a file that changes one of them changes that same key here. The commands of the menu Macro and Start or Stop Recording are known too (decision 724).
   1. The checks of Keyboard Shortcuts count, for the result of the whole file: a reserved key and a key that types text aren't taken over. A key that another command has goes to the command of the file, as in 6.1.
   2. The message is that of 6.5. Commands that Chrono Text doesn't have, plugins and own commands: only their number.
   3. Its macros are added as those of 6.3, with their keys and submenu. A step that Chrono Text can't do is left out, and the message names it under "Macros without steps that Chrono Text can't do:". A
      macro with no step left isn't added, and stands under "Not taken over:".
8. Chrono Text has the default shortcuts of another editor ready; they come in only with Yes
   to the question of 9.
   1. Every command in the list of description 26 gets exactly the keys of that editor. A command without a key there keeps its own when it is free. A key that does something there which Chrono Text
      doesn't have does nothing. Two exceptions: UI scaling › Smaller keeps Ctrl+Alt+-, as Larger keeps its keys, and F1 stays with Help › About.
   2. Other commands and custom texts keep their keys when those are free, and lose them when the ready-made shortcuts need them, also as the first of two keys. Ctrl+, and the keys of the shipped custom texts stay.
9. The shortcuts file of that editor is taken by File › Import... and by Keyboard Shortcuts, recognized by what is in it; comments and a comma too many are allowed. It holds only what was changed there, so it adds.
   When the shortcuts in use aren't those of 8, one question comes: "This file holds only the shortcuts that were changed. Load the default shortcuts of that program first?",
   with Yes (the default), No and Cancel. It doesn't come for a file that holds every shortcut of 8, as "VS Code.json" and a copy of it do: then a command in it gets the keys of the file only, and the other commands keep theirs (decision 724). The Import window before it says "This file has the keyboard shortcuts of VS Code." (decision 723).
   1. Later lines win. A line can take a key away from a command, or all its keys. A line with a condition counts only when that is about the text having the keyboard. Left out: more than two keys, a command
      with arguments, a key that Chrono Text doesn't know.
   2. The message at the end is that of 6.5. A damaged file changes nothing, and nothing in a file can make the program run or open something.

### Find

1. Search › Find... (Ctrl+F) opens the window on its tab Find. Find Next (F3) and Find Previous (Shift+F3) work with the
   window open or closed, with the last text and options, also after a restart; with no text they open the window. They
   are ordinary commands, in the section Search of Keyboard Shortcuts, and work in the window too.
   Each has its own direction, whatever Backward direction says.
2. The window has the tabs Find, Replace and Find in Files. It is not modal and stands above the main window only. Its height is
   fixed, and larger on Find in Files, its width is the user's; size and place are remembered. Esc, Close and the title bar hide it, and
   the text gets the focus back.
3. Opening it from the text fills "Find what" with the selected text, or else the word at the caret; when that is too long
   or there is none, the last text stays. The field gets the focus with its text selected. Ctrl+F in the window itself
   leaves the text. A text of several lines is searched as it is; the field shows its line endings as blanks.
4. "Find what" keeps the last 10 texts, newest first, also after a restart.
5. Options: In selection (off, grey without a selection; ticked by itself for a large selection), Backward direction (off),
   Match whole word only (off), Match case (off), Wrap around (on), and the search mode Normal or Extended. All but In
   selection are kept for the next start. The third mode is Regular expression, see below. Without Match case, capitals and small letters are the same in every alphabet.
6. Extended: \n \r \t \0 \\ \xHH \dDDD \oOOO \bBBBBBBBB \uHHHH stand for a character; anything else stays as typed.
7. Find Next (the button, and Enter) searches in the chosen direction, Shift+Enter the other way. It starts behind the
   selection, or before it. The match is selected; out of view, it comes in the middle of the window, and folded lines
   around it open. Several selections become one. In selection doesn't count for it: Find Next searches the whole file.
8. The bottom line tells the result: that the search went on from the other side (green), that the text can't be found (red;
   its tooltip names the options that may be the reason), or the count (blue). The next action clears it. While the window is closed,
   the status bar shows it for 5 seconds.
9. Count counts in the selection with In selection, else in the entire file with Wrap around, else from the caret to the end
   or, backward, from the start to the caret; with a selection, such as a match that was just found, the selection belongs to it. Its number follows Regional Formats.
10. While the window is open, all matches in view have a background in the theme's colour; where a theme gives the colour of the
    text's own background, the colour of the text is used, so that it can be seen. The selected match keeps the colour of a selection.
11. Transparency (on): the window is see-through when it loses the focus, or always, as far as the slider says (60%; 20% to 100%).
12. In a file of 200 MB, typing and scrolling never wait for counting or the background. A search never changes the text, its
    saved state or its undo history.
13. The two Find All buttons: see "Search results".
14. Both fields hold at most 32,767 characters. When a text is cut off, however it came in, the bottom line says so in red.

### Going to places (the rest of the Search menu; description 17)

1. Select and Find Next / Previous: the selected text, else the word at the caret, becomes the text of Find, also in its window and history, and the next or previous match is
   selected. It is searched as a plain text, so the search mode of Find becomes Normal; the other options stay. Nothing at the caret: nothing happens.
2. Find (Volatile) Next / Previous: the same search, but Find keeps its text and options. It searches without Match case and Match whole word only, and with Wrap around.
3. Incremental Search opens a bar across the width of the window, between the text and the status bar. From left to right: close, move (to the top and back; remembered),
   "Find:" with its field, previous, next, Match case, Highlight all, Count, and the result. In a narrow window the tick boxes and the result go to a second row.
   1. It opens with the selected text, of one line, and with the focus in the field. The command again gives the field the focus; with the focus there, it goes to the next match.
   2. Typing searches at once from the start of the present match. Enter and F3 go to the next match, Shift+Enter and Shift+F3 to the previous one (or the keys chosen for those commands). It goes round.
   3. The result: "3/17" with Count on, "Phrase not found" (the text in the field gets that color too), "Reached end of text, continued from the top", "Reached top of text,
      continued from the end". Numbers follow Regional Formats. A change of the text clears it.
   4. Highlight all gives every match in view the color of "All matches while searching". Esc, in the bar, and the cross close it: the colors go, the text gets the focus, and the match stays selected.
   5. The tick boxes (off) are remembered and go into an export of the settings.
4. Go to... asks for a line or an offset in a small window, with where the caret is and the furthest place. An offset counts as Pos in the status bar, from 1. More than there is goes to
   the last one. An offset inside a character or a line ending goes to the place before it. A folded or hidden line opens. Go is grey while the field is empty.
5. Go to Matching Brace: from the bracket before the caret, else the one behind it, to behind its partner; the same command goes back. Select All In-between selects from one to the
   other, with both. Only brackets with the same color belong together. No bracket or no partner: nothing happens.
6. A bracket at the caret, one of ( ) [ ] { }, lights up with its partner, by itself and at once: the sign before the caret counts first, else the one behind it. With indent guides shown, the guide that joins them lights up too. Without a partner that bracket alone lights up, in the color of an error, also when another one stands on the other side of the caret.
   1. Brackets belong together by the rule of item 5. The colors are those of the theme ("Matching braces" and "Braces without a match" in the Theme Editor).
   2. Each text area shows its own caret's; with more than one caret the main one counts. It isn't printed and is no change of the file.
   3. A partner that is far away lights up a moment later; typing never waits for it. A large file does without, unless "Matching brackets" is left on in Preferences › Files › Large files, which holds for tags too.
7. Find characters in range... opens a window that stays beside the text: Non-ASCII characters (chosen at first), ASCII characters (0-127), or a custom range (0-255); up or down
   (down), and Wrap around (off). It selects the next whole character whose number is in the range; a line ending of two characters is found as one. Wrong numbers, nothing found and
   going round are told at the bottom of the window.

### Search results (Find All; description 18, version 4)

1. A panel is docked at a side of the window: Search Results at the bottom, over the full width, above the status bar. Its height can be dragged, its x closes it, and a button pulls it
   loose into a window of its own and puts it back. Its height and whether it is loose are remembered; the size follows the scale. Every later panel works the same way; panels at one side share it with tabs, and a panel
   that may stand at the left or the right remembers the side. No panel opens by itself at a start.
2. Find All in Current Document (with In selection: only there) and Find All in All Opened Documents put their results in the list, open the panel and give it the keyboard. The Find window
   closes, unless "Keep Find open after it" is on.
3. The list, newest search on top: the search with its numbers, search mode and ticks; the files with their numbers, by full path or the name of a new tab; the lines with every match in
   color. "One result per line" on: a line with two matches stands there once for each; off: once. Numbers follow Regional Formats. Of a line longer than 2,000 bytes a part is shown, with "..."
   and the match in view. The colors are those of the part Search results of the theme, which the Theme Editor has too.
4. A double click or Enter opens a result: the tab, or the file again, with the match selected and the keyboard in the text. On a search or a file it folds. Results move along with the text
   of an open tab. In a file that was closed and changed, the same words in that line are looked for, or else the caret goes to the line. A tab or a file that is gone: the status bar says so.
5. F7 goes to the list and from there back to the text. F4 and Shift+F4 open the next and the previous result of the newest search, and go round. The three are grey without results.
6. The menu: Find in these search results... (the lines of the search at the caret that hold a text, as a new search), Fold all, Unfold all, Copy, Copy Selected Line(s), Copy Selected
   Pathname(s), Select all, Clear all, Open Selected Pathname(s), Word wrap long lines and Purge for every search; those two are remembered. Delete takes the selected results, files or searches
   out of the list only, and the numbers follow.
7. Nothing found: the list and the bottom line of Find say so, and Find stays open. The list is gone after the program closes.
8. It searches beside the window, which stays usable. Closing Find stops it. One search shows at most 1,000,000 results or 200 MB of text, then it says "(stopped)".

### Find in Files (description 18, version 5)

1. Search › Find in Files... (Ctrl+Shift+F) opens the Find window on its tab Find in Files, in the same way as Find...: a selected text is taken. Find what, Replace with, Filters and Directory; the last two
   remember what was used, as many as Preferences says. "..." chooses a folder, "<<" takes that of the current file. In all sub-folders (on), In hidden folders (off; those whose name starts with a dot). Match whole
   word only, Match case and the search modes are those of Find. Buttons: Find All, Replace in Files, Close.
2. Filters: names with * and ?, separated by spaces or semicolons; capitals don't count. Empty and "*.*" are every file. "!" in front leaves files out, "!/build" the folder at the top and "!+/build" at any depth.
   A "?" shows these examples.
3. The directory is the last one, or that of the current file with the setting, or when there is none yet. A directory that doesn't exist: the bottom line says so in red. "~" is the home folder.
4. Searched is what a file holds on disk, and of a tab with unsaved changes its text, unless "Search the saved file, not the open tab" is on. The encoding is recognized as at opening. Files that aren't text (a
   null character in the first 64 KB, and not UTF-16), files of 2 GB or more, and files and folders that may not be read are skipped and counted: "(12 hits in 3 files of 40 searched, 5 skipped)". A folder that can
   be reached in two ways, through a link, is searched once. /proc and /sys are left out, unless the search starts there. A file deleted meanwhile is no error.
5. It runs beside the window, one search at a time. After 0.3 seconds a small window shows the folder, the file, the hits, and a progress bar once the number of files is known. Its Cancel, Esc and x stop the
   search; what was found goes to the list, with "(stopped)". Closing Find doesn't stop it.
6. The results come in the list of Search results, when the search is ready. Find closes as after Find All. Who went on working in the text keeps the keyboard there. Nothing found: the bottom line of Find says so.
7. A regular expression that takes too long in a file: that file counts as skipped, what was found in it before stays, and the search goes on. Find stays open then, and its bottom line says so in red.

### Replace in Files (description 18, version 6)

1. The button Replace in Files asks once, without counting first: "Replace all occurrences in: <folder>, for files: <filters>?", or "for every file?" without filters, and that files on disk are changed at once and Undo doesn't bring them back.
   Replace, and Cancel as the default button. The files are those of Find in Files, the replacing is that of Replace All. Then the same small window shows how much was replaced, with Cancel.
2. A file that is open in a tab: the text in the tab is replaced, as one step for Undo, and its file isn't written. The tabs come last. A tab that was closed meanwhile: its file stays as it is, and is named.
3. Every other file: each byte outside the replaced places stays, with the encoding, the BOM, the line endings and the permissions. A file where that can't be guaranteed isn't written, and is named. It is the
   old file or the new one, never a part: the new text is written beside it first. So a folder that takes no new files keeps its files as they are. A file without a match isn't touched, not even its date.
4. A file that another program changed since it was read isn't written. A link stays a link, the file behind it is changed; a file found in two ways is replaced once.
5. At the end the bottom line of Find says "Replaced 312 occurrences in 14 files.", and how many of them are open and wait to be saved. Files that couldn't be replaced are named in a message with the reason: read-only,
   the encoding can't hold the new text or doesn't fit the bytes, changed by another program, the disk is full, not writable, too large, a regular expression that takes too long. It names 15, and the number of the others.
6. Cancel stops between two files; what was replaced stays, and the line says how much, with "(stopped)". Tabs are not changed after Cancel.

### The Edit menu: lines, blanks, indent and case (description 19, version 7)

1. The commands of Indent, Line Operations and Blank Operations work on the selected lines. A line that is partly selected counts whole; one where the selection only ends at its start doesn't. Without a selection
   they work on the line of the caret or on the whole text. Each is one step for Undo. Nothing to change: no unsaved change, and the selection stays. Afterwards the selection covers the changed lines, the view stays,
   and bookmarks stay with their lines, also with Undo and Redo. With a block of columns or several carets nothing happens, but for Convert Case and the sorts. A million lines take at most seconds.
2. Indent: the line of the caret or the selected lines, one indent of the language more or less. An empty line among others stays empty.
3. Convert Case, for what is selected, also a block or several selections: Proper Case and Sentence case, each also as blend, where the other letters stay; iNVERT and ranDOm. An apostrophe inside a word starts no new
   word. A sentence starts at the beginning, after . ! ? with a blank behind it, and after an empty line.
4. Line Operations:
   1. Duplicate Current Line puts the copy below; the caret stays. Remove Duplicate Lines keeps the first of each; Remove Consecutive Duplicate Lines only looks at the line above. Capitals and blanks count.
   2. Split Lines splits between words, at the last edge column or else at the width of the window. A word that is wider stays whole. The blank stays at the end of the line, so Join Lines gives the same line again.
      Join Lines: two selected lines or more become one, with one space between them where there is none.
   3. Move Up and Move Down change places with the line next to them. Insert Blank Line Above and Below: the caret goes to the new line. Remove Empty Lines, also with the lines of only spaces and tabs.
   4. Reverse, Randomize and fourteen sorts; equal lines keep their order. With a block selected, its columns decide. By character, ignoring case, in the order of the desktop's language, as integers (numbers inside the
      text count as numbers; a minus counts at the start or behind a blank), as decimals with a comma or a dot (the number each line starts with; empty lines come first, also descending; a line without a number stops the
      sort and the status bar names it), and by length in characters.
   5. What stands behind the last line ending is no line. The last line keeps having no line ending when it had none.
5. Blank Operations: trim spaces and tabs at the end, the start or both; EOL to Space: the lines become one, with a space for each line ending between them, and the ending of the last one stays; TAB to Space up to the
   next tab stop; Space to TAB for all blanks or those at the start, where a single space behind a word stays.
6. A save and Replace in Files keep a file's access rules (ACLs) and its other extended attributes, with its owner and group as far as the system allows it. What can't be kept never gives anybody more rights than
   before. A drive that knows none of these: the save goes on.

### The Edit menu: comments, inserting, clipboard and read-only (description 19, version 8)

1. Comment/Uncomment uses the signs of the language of the tab. With a block of columns or several carets, or in a language without any sign, nothing happens. One step for Undo.
   1. Toggle Single Line Comment: each selected line by itself, or the line of the caret. A line with the sign loses it, with one space behind it; another gets it at its text, with a space. In Fortran (fixed form) and
      BaanC the sign stands at the start of the line. An empty line stays empty, but not in BaanC. Capitals don't count when a sign goes. Single Line Comment always adds one, Single Line Uncomment removes one.
      A language with only block signs, such as HTML: each line gets the pair.
   2. Block Comment puts the signs, with a space, around the selection or the text of the line of the caret; whole lines: the second sign stands at the end of the last one. Block Uncomment takes away the innermost pair
      around the caret or the selection, or the pair that is selected. A language without block signs does both per line. The selection stays on the same text.
2. Insert, at each caret, in the place of what is selected: Date Time (short) and (long) as Preferences › Regional Formats says, without seconds, the time first or the date first (Preferences › Editing › Typing and selecting);
   (customized) in the own format set there; an empty format puts nothing in. The names of months and days are in the program's language. A character that the encoding doesn't have: nothing comes in, and the bottom line names it.
3. Copy to Clipboard: the path, the name or the folder of the current file; the names or the paths of all tabs, one on each line. A new tab gives its name, and as its folder the one where Open starts.
4. On Selection uses the selected text, or the word at the caret (for a path: up to a blank, a quote, a bracket, or one of , ; = and |).
   1. Open File opens the file here and a folder in the file manager. A path that isn't a full one starts at the folder of the current file; ~ and variables such as $HOME are filled in. Open Containing Folder in File
      Manager shows the folder, with the file selected when the file manager can do that. What isn't there: a message with the path.
   2. Search on Internet opens the browser of the desktop with the search engine of Preferences › Search. Nothing is sent before the command is chosen. An own address without http:// or https:// gives a message.
      Change Search Engine... opens Preferences at that place.
   3. Redact Selection: every selected character becomes █, with Shift ●; line endings stay. In an encoding without those signs: # and a full stop. It is a step of its own for Undo.
5. Paste Special: Paste HTML Content and Paste RTF Content put the source text in, with the line endings of the tab; nothing when the clipboard has none. Copy, Cut and Paste Binary Content keep null characters and every
   other byte, within the program; another program gets the text.
6. Read-Only in Chrono Text, for the current tab (with a tick), for all tabs, or cleared for all: no command and no key changes the text then, its encoding or its line endings. The tab shows the read-only icon, as long as
   it has no unsaved changes. Replace All in All Opened Documents and Replace in Files name the tab as not replaced. Saving works, and Reload from Disk reads the file again. It is kept between starts.
   A file without write permission is no read-only tab: typing and every command work in it, and only saving it fails, with a message. It can be saved under another name.
7. Read-Only Permission, with a tick, takes away the permission to write the file itself, for everyone, or gives it back to those who had it (after a restart: to the owner of the file). Not allowed: a message with the
   reason. It is grey for a tab without a file.

### The Edit menu: several selections, automatic indent and selecting between two characters (description 19, version 9)

1. Multi-select looks for the selected text. Without a selection All takes the word at the caret, and the first press of Next or Skip only selects that word. Each command has four ways: no care for capitals and words, match case, whole word, both. With a block of columns nothing
   happens.
   1. Multi-select All: every place in the text becomes a selection with its own caret. The place the user had stays the main one, and the view doesn't jump. With more than 10,000 places a question says how many there are, and that typing
      is slow then.
   2. Multi-select Next adds the next place, going round, and shows it. Undo the Latest Added Multi-Select takes the last one away. Skip Current && Go to Next Multi-select leaves the last one out and takes the next, in the way that was used
      last.
   3. Typing, deleting, copying and pasting work at every caret.
2. Automatic indent (Preferences › Editing › Indentation) works while typing with one caret, never when pasting. The kind of indent and its width are those of the language. Enter and its indent are one step for Undo.
   1. None: a new line starts at the left. Basic: it gets the indent of the last line above that isn't empty. Enter at the start of a line or in the middle of its indent adds nothing.
   2. Advanced, in languages with braces (C, C++, Java, C#, Objective-C, PHP, JavaScript, TypeScript, JSP, CSS, Perl, Rust, PowerShell, JSON, JSON5, Go, Swift, Dart, Zig): behind "{" one indent more; between "{" and "}" the "}" goes to its own
      line. After if, else, for, foreach or while without a brace the next line gets one more, and the line after it goes back; not in CSS, Perl, Rust, PowerShell and JSON. "{" or "}" typed alone on a line goes to the indent of its pair.
   3. Advanced, in Python: one more after a line that ends with ":". In HTML, XML and ASP: one more after a start tag, but not after one without an end tag, such as <br>; a closing tag alone on its line goes back to its start tag. Comments
      don't count. Every other language: as Basic.
3. Ctrl + double click selects what stands between the two characters of Preferences › Editing › Typing and selecting, without them; pairs inside are skipped. It looks on the line, or in the whole text with Across lines. When both characters are
   the same, such as two quotes, the nearest at both sides on the line count. No pair: the word. With one of the two fields empty it is what it was without this setting.

### The Edit menu: Character Panel and Clipboard History (description 19, version 10)

1. Both are panels at the right side, or at the left when dragged there, with the docking of Search Results. The menu item has a tick while the panel is open, also behind a tab, and opens and closes it. Opening gives the list the keyboard;
   Esc goes back to the text.
2. Character Panel: the values 0 to 255 with the columns Value, Hex, Character, HTML Name, HTML Decimal and HTML Hexadecimal. What can't be seen has a name, such as NUL, TAB and Space. Above 127 the characters of the encoding of the tab stand there
   when each is one byte, otherwise those of Windows-1252. A double click or Enter puts what is in that column in the text at the caret, the character itself in the column Character, and the keyboard goes to the text. An empty cell puts nothing in.
3. Clipboard History: every text that was copied or cut since the program started, in other programs too as far as the desktop tells it, the newest on top, no text twice. One line for each, long ones shortened, the beginning in the hint. A double click
   or Enter pastes it at the caret, with the line endings of the tab.
   1. It is only in memory: never in a file, and gone when the program closes. What a password manager marks as secret isn't taken. At most 200 texts and 50 MB together: the oldest go. One text larger than that isn't taken.
   2. Delete removes one, Ctrl+C copies it. The menu: Copy, Delete, Clear All. The chosen text stays chosen when it moves or a new one comes on top; while the keyboard isn't in the list, the newest is chosen.

### The Edit menu: Auto-Completion (description 19, version 11)

1. A list at the caret, inside the window: below the line, or above it when there isn't room. Up, Down, Page Up and Page Down choose, Tab and Enter insert, each when Preferences says so, a click inserts, Esc closes. Typing on narrows it; it closes
   when nothing fits or the caret leaves the word. The keyboard stays with the text. An icon tells functions, words, files and folders apart. What is inserted is one step for Undo.
2. While typing, from the number of characters in Preferences, at the end of a word and never inside one:
   1. Functions: the names in the definition file of the language that begin with what was typed, also with a sign in front or inside, such as #include, font-family or Console.Write. Short list off: the whole list of the language, at that place.
      Never in a comment or a text between quotes. A sign alone, such as "=", opens nothing.
   2. Words: every word of the text that begins with it, but not the word at the caret. In a file above 10 MB only the words around the caret. At most 5,000 at once; typing on finds the others. Typing never waits.
   3. Capitals count or not as the definition file says; in a language without one they count.
   4. Enter gives a new line when the list opened by itself and what was typed is a complete word of it already, unless another row was chosen with the arrows. Tab or Enter that would change nothing does what it always does.
3. Function Completion (Ctrl+Space) lists the functions at once. Word Completion (Ctrl+Enter) the words; a single one goes in at once. Path Completion (Ctrl+Alt+Space) the folders and files from the path before the caret, with ~, variables such as $HOME and
   blanks in names, or from the folder of the file; hidden ones after a typed dot; a folder typed to its end shows what is in it.
4. The definition files are in the program, one for each of 34 languages; a language without one has its keywords. A file of the user with the same name in the folder autoCompletion, in the program's settings folder, goes before it. They are read at the first
   use of a language. A damaged file counts as no file.
5. Function Parameters Hint: after "(" of a known function, or by command (Ctrl+Shift+Space), a box above the line, or below it when there isn't room, with the result, the name and the parameters, the present one bold, and the explanation under it. It follows the
   commas and the caret, shows the function around it after ")", and closes at the last ")" or with Esc. With several forms it says "1 of 3" with arrows; Previous and Next Hint (Alt+Up and Alt+Down) go round.
6. Close automatically, each kind of its own: the closing sign comes behind the caret; typing it goes over it; Backspace between the two removes both. With a selection the pair goes around it, and the selection stays. A quote isn't doubled inside a word, right
   before one, or when it closes a text that is open on the line. In HTML, XML and PHP the closing tag comes after ">" of a start tag, not for a tag that needs no end, nor in a comment.
7. With several carets or a block of columns, and in a tab that is read-only, nothing of this happens.

### The View menu: how the text is shown (description 20, version 12)

1. Show Symbol, for every tab and at the next start too, each with a tick: Space and Tab (dots and arrows), End of Line, Non-Printing Characters (such as a no-break space and the marks of direction), Control Characters && Unicode EOL (on at first; off,
   they take no room), All Characters (these four together; its tick is there when all four are on), Indent Guide (on at first) and Wrap Symbol (a sign where a line goes on at the next row). The colors are the theme's, for line endings and non-printing
   characters when Preferences says so.
2. In ErrorList and Escape Sequence (ANSI) texts the escape sequences show only with All Characters.
3. Word wrap is of the current tab, has a tick and is kept with the open file. The line at the top of the window stays there. Preferences gives it to new and opened tabs.
4. Folding, in the languages that have parts to fold: a margin beside the text with the signs of Preferences in the colors of the theme, the part around the caret in its own color. A click folds or unfolds, Ctrl+click with all parts inside. A line stands under what is folded.
   1. Fold All, Unfold All, Fold and Unfold Current Level (the part around the caret), Fold Level and Unfold Level 1 to 8. With "Fold and unfold with the same command" each undoes what is done already.
   2. A caret in what is folded goes to the first line of it. Searching, Go to, Undo and typing open what they need. Folding is no change of the text. What is folded stays so when the file is read again and between starts.
5. Hide Lines: the selected lines, or that of the caret, go away between two small arrows in the margin of the bookmarks, which is there for them also when bookmarks don't show. A click on an arrow brings them back. Never the first and the last line of the text. Lines
   beside hidden ones join them. They stay hidden when parts are folded and unfolded, come back when the caret or a search result gets there, and are kept as long as the file is open.

### The View menu: the window and the file (description 20, version 12)

1. Full Screen (F11): the text with its tabs over the whole screen. Post-It (F12): only the text, without a title bar and above the other windows. Distraction Free Mode: the whole screen, only the text, with empty room at both sides as Settings says. Menu bar, status
   bar and panels are gone in each; a message still shows in the status bar for a moment.
   1. One at a time. The same command, Esc, and a small button at the top right lead back to exactly the place, size and panels of before. Esc first closes what is open over the text and ends more than one caret. Alt opens the menu, and the keys of the menu work.
   2. A start is never in one of them, also after a crash.
2. Always on Top, with a tick, until the program closes. Under Wayland a program can't do that: it is grey there, and a Post-It is not above the other windows.
3. View Current File in: Default Browser, and Firefox and Chrome (or Chromium) when installed. Grey for a tab without a file. The browser shows the file on disk, without unsaved changes.
4. Summary... shows path, created (when the disk keeps it), modified, characters without line endings, words (between white space), lines, length in bytes (as in the status bar), and the selected characters, bytes and ranges, as Regional Formats says. The text can be selected and copied.
5. Monitoring (tail -f): the tab follows its file. What is added on disk appears within a moment, and the caret goes to the end. The tab is read-only meanwhile and shows an eye; the menu has a tick. Only what is new is read, and the window stays usable when it is much.
   1. It never changes the file. With unsaved changes it doesn't start, and says: Save the changes first, then start monitoring. Grey for a tab without a file.
   2. A file that became shorter, or that is a new file with the same name, is read from its start. It stops when the file is gone, with a message in the status bar, and when the tab gets another file name. A next start of the program doesn't go on with it.
   3. Once something was added, Undo no longer goes back to before it.

### The tabs (the View menu and Preferences › Window › Tabs; description 20)

1. View › Tab chooses the 1st to the 9th tab, the first, last, next and previous one (round), and moves the current tab to the start, the end, forward or backward. Apply Color 1 to 5 and Remove Color: the color is in front of each item.
   A colored tab shows its color when it isn't the active one too, less strong. The color is kept with the open file. The five colors are those of the theme, for light and dark; a theme without them has those of the default theme.
   A color on which the name can't be read well is moved towards the plain tab. Where the dot for unsaved changes can't be seen well on a color, it has a ring around it.
2. The menu of a tab (right click; that tab becomes the active one; or the menu key or Shift+F10 on the tabs): Close, Close Multiple Tabs, Pin or Unpin, Save, Save As..., Open into, Rename..., Move to Trash, Reload, Print..., Read-Only,
   Read-Only Permission, Copy to Clipboard, Move Document and Apply Color to Tab. What doesn't work yet is grey. A right click beside the tabs opens no menu, a double click there makes a new tab, and a middle click on a tab closes it.
3. Preferences › Window › Tabs, all off unless said:
   1. Hide: no tabs; the title of the window names the file.
   2. Several rows: as many rows as the tabs need, at most half of the window; then they scroll.
   3. Vertical: the tabs stand one below the other at the left side. The width can be dragged, and is kept. It goes before Several rows, which is grey then.
   4. Small tabs (on), in pixels at a scale of 100% (the owner, 24 December 2026). Off: a tab is 32 high and at least 140 wide, with the normal text of the program. On: it is 12% smaller, 28 high and at least 120 wide, and its text is 6% smaller.
      There are always at least 6 pixels between the left and right border of a tab and what is in it. A name is never cut, and never stands over a sign or a button, to keep a tab small: the tab becomes wider.
      The heights and the text are the same in Several rows and in Vertical. In Vertical a tab is as wide as the column, so the smallest widths don't count there.
   5. Lock the order: a tab can't be dragged. The commands that move it still do.
   6. Longest name, 0 is no limit: a longer name is cut in the middle with "...", so that the extension stays; the hint has the whole path.
   7. Only the pin of pinned tabs: the other tabs have no pin button.
   The dot, and no room for buttons on inactive tabs, are the same in every form.
4. Ctrl+Tab and Ctrl+Shift+Tab. Show a list (on): the open files in the middle of the window as long as Ctrl is held, with the sign of their state, name and folder. Tab, the arrows and the mouse choose; letting go of Ctrl or a click opens, Esc leaves it.
   Without the list each press goes to another tab at once. Most recently used first (on): the order in which the tabs were used, else that of the tabs. A key the user gave to a command goes before it.
5. Preview, When pointing at a tab: after half a second a small picture of that tab's text, with its path in place of the hint; never for the active tab.

### Two texts side by side (the View menu; description 20, version 14)

1. Move to Other View takes the tab to a second area with its own tab bar beside the first; Clone to Other View shows the same text in both. Both are in the View menu and in the menu of a tab. The last tab of the first area can't be moved away: the item is grey. The second area closes with its last tab; when the first one loses its last tab by closing, the second takes its place.
2. A clone is one document: a change shows at once in both, with one Undo, one state of changes, one set of bookmarks, the same hidden lines, and the same word wrap. The caret, scrolling and folding are each area's own; the zoom is the one level of text area scaling. A cloned tab has no second clone. Moving it to the other area closes it here.
3. The line between the two can be dragged; a double click makes both equal; a right click on it offers Rotate to Right and Rotate to Left, which put the areas beside or below each other. Place and direction are remembered. A tab can be dragged from one tab bar to the other, not when the order is locked.
4. Every command works on the area that had the focus last: the bar on its active tab is blue, that in the other area grey. Focus on Another View (F8) goes to the other one. A new tab opens there, and View › Tab, Close All to the Left and Close All to the Right count only its tabs. A file that is open in either area is shown there, not opened again.
5. Closing one of two clones never asks and loses nothing; closing the last one asks as always. Save All, Close All, Find All in All Opened Documents, Replace All in All Opened Documents and the number of files count a clone once. Close All But Active Document leaves only the active tab.
6. Synchronize Vertical Scrolling and Synchronize Horizontal Scrolling: both areas move the same number of lines or columns, from where they stood when it was switched on; another tab in one of them starts from where it stands then. The two are grey, and off, without a second area, and a start begins with them off.
7. Post-It and Distraction Free Mode show only the area in use; Full Screen shows both.
8. The areas, which tab stands where, the clones and their places are kept for the next start, unsaved changes included, also after a crash. A list of tabs of an older version opens as before, in one area.

### Compare (the View menu; description 48)

1. View › Compare › Compare puts two open files beside each other, with equal lines level, and marks what differs. "Set as First to Compare" chooses the first of them, in that menu or in the menu of a tab; "[1]" stands behind its name until the next Compare. Without a first file, two areas are compared
   as they are, or else the active tab with the tab before it. The first file, or the other tab, is the old one and stands left or on top. Compare in a tab that is compared already compares again.
2. "Compare Selected Lines" compares only the whole lines that are selected in both files. "Diff since last Save", "Compare with Clipboard", "SVN Diff" and "Git Diff" compare the tab with the file on disk, the text of the clipboard, what the last update or commit left in the SVN working copy, and the last
   commit in Git. The older text comes in a read-only tab of its own, "x ** Last Save" and so on, that is never saved, isn't kept for the next start and closes with the comparison. Git and SVN are read from the files of the repository alone: no program, hook or filter runs, nothing is written and no server is asked,
   so the folder of a stranger is safe.
3. Where one text has lines that the other lacks, the other shows an empty space. It is only on the screen: never in the text, the file, Undo, the line numbers, a search, a copy or on paper. Lines stay level with word wrap, folding, hidden lines, zooming, missing lines above line 1, and areas below each other.
   Both texts scroll together; the two items for synchronizing are on and gray while they do.
4. An added, a removed, a changed and a moved line each have a background and a sign in a margin: plus, minus, not equal, and an arrow up and down. The words that differ in a changed line are lit. Bookmarks, change marks and Mark stay visible. The letters stay readable: where a color of the theme is too weak on a
   background, it becomes lighter or darker there, up to 4.5 to 1, and 7 to 1 in high contrast.
5. Lines are compared by their characters: line ends and the encoding make no difference. A block of removed lines beside a block of added ones is paired by likeness. The ticks Ignore Spaces, Ignore Empty Lines, Ignore Case and Detect Moves (on at first) change what shows at once. A long comparison has a window with
   a bar and Cancel, which leaves everything as it was; two large texts that differ in nearly everything get a coarser result within seconds.
6. Previous, Next, First and Last go to a difference: lines beside each other that differ. Both carets go there. The status bar shows which difference it is, how many there are, and the numbers of added, removed, changed and moved lines.
7. Navigation Bar shows a narrow strip right of the texts, with a column for each whole text, the differences in their colors, and a frame around the part in view. A click goes there, dragging and the wheel scroll. Its left edge makes it wider.
8. The user can go on working. After a change the comparison is outdated, as the status bar and the tooltip of the tabs say; the marks stay with their lines until Compare makes them new. Closing one of the two tabs, "Clear Active Compare" or "Clear All Compares" ends it, and each tab goes back to its area and its place. More
   comparisons can be there at the same time: choosing one tab of a pair shows the other too. Comparisons aren't kept for the next start; the tabs then stand where they were before.
9. Equal files: a message says so and asks whether to close them (No at first). Different encodings: a message names both, before a new comparison. Nothing to compare with, no Git or SVN data, and an unchanged file each have their message.
10. Preferences › Compare: whether a file that was set as first is the old or the new one; whether the old one stands left or on top, or right or below; the previous or the next tab without a first file; the message about encodings (on); wrapping around at Next and Previous (off); going to the first difference after comparing again (off); and a compact
    navigation bar (on). The settings and the ticks of the menu are part of an export.
11. The six colors stand in the editor themes and in the Theme Editor, with an example. An imported VS Code theme gives its colors for added and removed lines.
12. The keys: Ctrl+Alt+1 for the first file, Ctrl+Alt+C for Compare, Ctrl+Alt+X and Ctrl+Alt+Shift+X to clear, Ctrl+Alt+V for SVN, Ctrl+Alt+G for Git, Alt+Page Up and Alt+Page Down for the previous and the next difference, with Ctrl+Alt for the first and the last. "Diff since last Save" has none, because Ctrl+Alt+D inserts the date.

### Document List and Document Map (the View menu; description 20, version 15)

1. Document List: a panel, at the left side at first, with the open files: the sign of their state, name, extension and folder. The file in use is chosen, and always in view. Colors of tabs show here too. Pointing at a row shows the whole path. With two areas both show, with a line between them; a clone has a row in each.
2. A click or Enter opens a file and goes to its text; Esc goes back to the text. A middle click closes it, with the question of always. A double click on the empty room makes a new tab.
3. A click on the head of a column sorts by it: up, down, and back to the order of the tabs, which itself doesn't change. A right click on the head has three ticks: "Ext.", "Path" and "Group by View" (all on). Without the group there is one list, with a clone once. Without "Ext." the name has its extension. The ticks and the widths of the columns are remembered.
4. A right click on a row opens that file and shows the menu of a tab. Ctrl and Shift choose several rows; the menu then works on all of them, and they stay chosen. Copied names, paths and folders come one per line. Close All but This keeps the chosen ones. Close All to the Left and to the Right are grey then.
5. Document Map: a panel, at the right side at first, with the text of the tab in use very small, in its colors, and a see-through box in the theme's color "Document map" around what is in view; where that color hardly shows, the line around the box has the color of the text. A long text moves along. It follows word wrap, folding, hidden lines, the zoom and scrolling sideways.
6. A click brings that place to the middle of the text; dragging and the wheel move the text. With the focus in the map Up and Down move one line, Page Up and Page Down one page. The caret stays where it is. Esc goes back to the text.
7. Typing never waits for the map: it follows a tenth of a second later. With very long lines (more than 400,000 bytes in the part it would show) it is empty, with a sentence that says why.
8. Preferences › Window › Tabs › Preview, At the document map (off): pointing at a place in the map shows that part of the text in its normal size beside the map, after a moment; it goes on with the mouse.

### Folder as Workspace (the View menu; description 20, version 16)

1. A panel, at the left side at first, with one or more folders ("roots") and what is in them: folders first, then files, both by name, 2 before 10, hidden ones too. A root stays in the order it was added. Nothing in the panel changes, moves or deletes anything on disk.
2. File › Open Folder as Workspace... asks for a folder, opens the panel and adds it. A folder that is inside a root already isn't added: the panel goes to it. One that contains a root isn't added either, and a message says which root. File › Open Containing Folder › Folder as Workspace does the same with the folder of the current file; it is grey for a tab without a file.
3. A folder is read when it is unfolded, in the background: a slow or very large one never stops the window. Every two seconds the panel looks whether an unfolded folder changed, on every kind of disk: what is new, gone or renamed shows by itself, and what was chosen and unfolded stays so.
4. Three buttons: Unfold all, Fold all and Locate the current file (grey when its file isn't in a root). Unfold all stops at 2,000 folders, and the status bar says so.
5. Double click or Enter opens a file and goes to its text; on a folder they unfold or fold it. Delete takes a root out of the panel. Esc goes back to the text. Pointing at a root or a file shows its path. A file that went a moment ago gives a message, never the question whether to create it.
6. Right click, or the menu key. On the empty room: Add..., Remove All. On a root: Remove; on a root and a folder: Copy Path, Find in Files..., Open in File Manager. On a file: Open, Copy Path, Copy File Name, Open in Default Program, Open in File Manager. A program, a script that may be run or a starter asks first before it opens in its default program. Open in Terminal, on everything that is there, opens a terminal in the folder, or in the folder of the file.
7. The roots and what was unfolded are kept between starts. A root that isn't there, such as a drive that isn't connected, stays, grey and empty, and shows again as it was when it is back. So does a folder that may not be read.
8. Links to folders show. They can be unfolded with Preferences › Files › Opening and saving › Follow symbolic links in Folder as Workspace (off). Unfold all doesn't go into a folder that is also one of those it is in.

### The file on disk (the File menu; description 21, version 18)

1. Open Containing Folder: File Manager shows the folder, with the file selected when the file manager can do that; Terminal opens a terminal in that folder; Folder as Workspace puts the folder in its panel. Open in Default Viewer opens the file in the program the desktop uses for this kind of file. A program, a script that may be run or a starter asks first. When that program is Chrono Text itself, a sentence says so and nothing opens.
2. The terminal is the one the desktop or the user chose (`xdg-terminal-exec`, the variable `TERMINAL`, the settings of KDE Plasma), else that of the desktop, else the first known one that is installed. Without one, a sentence says so.
3. Rename... asks for a name, with the part before the extension selected. The file stays in its folder. A sentence between the field and the buttons says why a name can't be, and OK is grey then: an empty name, one with a "/", one the disk doesn't take, or one that exists. An existing file is never replaced, also not one that appears at the last moment. Unsaved changes stay unsaved changes; bookmarks, folding, color, pin and the second tab stay. The language follows the new extension, unless it was chosen by hand. Monitoring goes on.
4. For a tab without a file Rename... changes only the name of the tab; it can't be empty or the name of another tab. The name is kept between starts and offered at the first save.
5. Move to Trash asks, with Cancel as default; with unsaved changes the question says that they are lost. The file goes to the trash of the desktop, from which it can be put back, and its tabs close. When that isn't possible, a sentence says so and the file stays: it is never deleted for good.
6. All this is for the active tab, also in the menu of a tab. A tab without a file has only Rename... With several tabs chosen in the Document List they are grey.

### Sessions (the File menu; description 21, version 18)

1. Save Session... writes the tabs with a file to a session file, in the XML format of the reference program, so that such files go both ways: of every tab the path, the area it is in, selection and view, language, character set, Read-Only, pin, color, word wrap, bookmarks and folded lines. The tick "Save Folder as Workspace too" (off; grey without folders there) adds the folders of that panel with what is unfolded. Tabs with text but without a file are named in one message after it. Without any tab with a file the item is grey.
2. Load Session... adds the files of a session to the tabs. A tab that is open stays as it is, with its unsaved changes, color and place. Files that are gone or can't be read, and paths of Windows, are named in one message. A file that isn't a session, or is damaged, gives a sentence and nothing changes. Folders come in Folder as Workspace, beside those that are there. A language other than the file's own counts as chosen by hand.
3. With Preferences › Files › Opening and saving › Extension of session files, a file with that extension opens as a session from Open... and the command line; from the recent files and the panels it opens as text.
4. Restore Previous Session brings back the tabs of when the program was last left, as the start does with Reopen the files of last time, also when that setting is off. It is grey when they are all here. What is open stays. Files that are gone are named in one message. It works more than once: a tab that came back and was closed comes back again, with the unsaved text it had then.
5. An unsaved text that was kept for a file that is open again comes in a tab of its own, without a file, named as "notes (previous).txt".
6. Leaving the program without any file or unsaved text keeps the session of before. With Reopen the files of last time off, the files that were open when the program was left are kept, and no unsaved text, because leaving has asked about it.

### Backup, large files and dropped files (Preferences › Files; description 21, version 20)

1. Backup: When saving, keep the old file: No (the default); Simple: name.bak beside the file, in place of the one of before; With date: name.2026-12-16_143005.bak in a folder "chrono-text-backup" beside the file. In a folder of its own (off): all copies go there under the same names, and the folder is made when it isn't there; without a name for the folder they are beside the file, and a name without a path, such as "backups", is a folder beside the file. The copy is the file as it stood on disk before this save, with its dates and permissions. Every save over an existing file makes one, also Save As, Save a Copy As and Replace in Files; a new file and a large file don't.
2. A copy that can't be made: "The old version of the file could not be kept in "folder". Save anyway?", with No as default. After No nothing is saved, and the file on disk stays as it was. In Replace in Files such a file isn't changed, and is named at the end.
3. Large files: Limit what large files do (on), from 200 MB (1 to 2046). Such a file has no language colors and no folding, whatever its language. Off too, unless left on: matching brackets and tags, completion, highlighting the same word, and links. Turn word wrap off (on): when the file is opened; the user can turn it on again. The hint of the tab says that it is a large file. The limits are those of the moment the file is opened, also when it comes back at the start.
4. From 2 GB on a question comes before a file is opened, with No as default, unless Open them without a warning is on. Not at the start, for the files of last time. A file of more than 2 GB can be opened, changed and saved. It never has colors or folding, also with the limits off. One that doesn't fit in the free memory isn't opened, and the message says how much it needs; at the start its tab is empty and can't be changed.
5. Files dropped anywhere on the window open as tabs, the last one in front; with two areas of tabs in the one under the mouse. A session file opens as a session. Their path never gets into the text, and they are never moved. What can't be opened is named in one message.
6. A dropped folder goes to Folder as Workspace. With Dropping a folder › Opens its files (off) its files open, those in the folders in it too; above 200 files, the dropped files counted too, a question with the number comes first.
7. Dropped text goes into the text at that place, as before.

### File types and the folder of the settings (Preferences › Files; description 21, version 20)

1. File types: a list of the languages with ticks. A ticked language: its kinds of files open with Chrono Text in the desktop, for this user. The list shows what the desktop says now, again each time the page comes up; a half tick: some of its kinds. Beside it, for the chosen language: its extensions, and the programs that open them now.
2. Apply changes only the kinds that were ticked or unticked. Unticked, the program that had the kind before gets it back, else the desktop chooses: KDE then takes the program of the kind it descends from, so Java follows C there. The rest of the user's file types stays as it is, and nothing is changed by starting the program. Installed, Chrono Text is in the desktop's list "Open With" for every kind of text file (decision 273); on GNOME and desktops like it among all programs, not among the recommended ones. A kind that belongs to several languages, such as that of .h, changes for all of them. The page has no Restore Defaults.
3. "Files: ..." names only the extensions that have a kind of text on this desktop. A kind for something else is never taken: .as is a spreadsheet, .pm6 a page layout, .smd and .pack are something else too, and .svg is a picture; they aren't named, and no message is shown about them. A language without any extension that works on this desktop isn't in the list. Where Chrono Text isn't installed, all languages are there, all gray, and a sentence says why.
   1. The `.deb` and the `.rpm` bring the kinds of file that desktops don't know, such as Swift, Zig, INI and Assembly, so every language has a tick box that works. Scripts, web pages and XML, which the desktop recognizes already by what is in the file, stay of that kind: a .bash script can still be run, and .shtml, .jsp and .aspx open in the browser until they are ticked. Where a desktop knows an extension itself, its own kind wins. After an uninstall these kinds are gone. .out, .copy, .las, .bc and .cdb aren't among them, because such files are often no text: a.out is a compiled program, photo.png.copy a picture, and the others are laser scans, compiled code and databases. .pb is there although it is often no text, because it is the only extension of PureBasic. .inc belongs to Pascal and is called an include file, because other languages use it too. For the same reason other extensions that are in common use for something else have a name without a language in the file manager: "Source code", such as .s and .pro, or "Text file", such as .conf.
   2. .ts belongs to TypeScript, with a kind of its own. A tick from before 1.3.183, which was for Qt translation files, doesn't count for it and is left as it is. A video with that name is still a video, and a translation file of Qt still that: the desktop looks what is in the file. A damaged video counts as TypeScript.
   3. Installing Chrono Text changes the program of no file (decision 689): a double click opens what it opened before, on KDE, GNOME and other desktops, and a new kind opens with the user's own program for text, until its language is ticked. So the desktop entry names plain text alone, from which every kind of text descends. On a computer where neither the desktop nor the user has a program for plain text, the desktop picks one itself, and that can be Chrono Text. The other exception is a file with one of these new extensions that holds something else, which the desktop recognized by what is in it: an .inc with PHP or a .conf with XML opens with the program for text too. Chrono Text is offered in "Open With" for the new kinds and for .svg, and doesn't become their program by itself.
4. Startup › Keep the settings in another folder: an empty folder gets a copy of the settings, the own themes and the own definition files. A folder that holds settings of Chrono Text asks which to use: the settings of now, which replace those, or those in the folder; or Cancel. It works from the next start on, with everything as the program left it, and a sentence says so. The old folder stays as it is. Without the tick the settings come back to this computer in the same way.
5. The choice of the folder, unsaved texts, the copies and the session stay on this computer. A factory reset deletes the settings in the folder in use, and leaves the choice of the folder.
6. A folder that can't be written is refused with a sentence. At a start where the folder can't be reached, the settings of this computer count for that time, with one sentence; changes to them are not kept, neither here nor there. When the folder is there again at a later start, it counts again. When the copying fails, the settings stay where they were, with a sentence.

### Printing (the File menu; description 21, version 19)

1. Print... (Ctrl+P, also in the menu of a tab and on the toolbar) opens the print window, with every printer of the computer and Print to File (PDF), and with Selection when there is one. Print Now prints at once on the default printer: the selection, or else the whole text. Without a default printer a sentence says so, and so it does for an empty text.
2. On paper: the text in the fonts and sizes in use on the screen (those of the theme, or those of Preferences › Text area › Theme when themes may not override them; the owner, 17 December 2026), whatever the zoom on the screen, wrapped at the edge of the page, with the colors of its language. Folded and hidden lines are printed too. Of several selected parts each one starts on a new line. Line numbers are those of the text; a line that goes on at the next row has one number.
3. Colors: As on screen, with the background of the theme behind the text (the margins, the header and the footer stay white); Inverted, light for dark; Black on white; No background color: the colors of the theme on white, and of a dark theme made dark enough to read.
4. Margins go before those of the print window; 0 is that of the printer, and none is smaller than the printer can. Margins that leave no room for text give a sentence.
5. The header and the footer stand on every page when one of their three texts has something in it, with a line under the header and above the footer. Variables: $(FULL_CURRENT_PATH), $(FILE_NAME), $(CURRENT_DIRECTORY), $(CURRENT_PRINTING_PAGE), $(SHORT_DATE), $(LONG_DATE) and $(TIME); dates and the time follow Regional Formats. A text that would run into another one is cut in the middle, as far as needed.
6. After half a second a progress shows, with Cancel. The window keeps reacting, and a long text, also one of a single line, takes no more memory. A PDF file takes the place of the one that was there, with its rights, only when it is complete: after Cancel, or on a full disk, the old one stays. After Cancel nothing at all comes out of a printer.

### Function List (the View menu; description 20, version 16)

1. A panel, at the right side at first. At the top a search field and the buttons Sort, Reload and Preferences (one tick: Sort functions (A to Z) by default, off). Below it a tree: the file, under it the classes with their functions, then the functions without a class, as in the text or, with Sort, A to Z.
2. Double click or Enter goes to a function: its line comes at the top of the text and is selected, the caret at its start, and the text gets the keyboard. On a class they fold or unfold it. The function the caret stands in is marked, also while the caret moves; in a folded class the class is.
3. Search shows the functions that contain what was typed, capitals not counting. Esc empties the field, a second Esc goes to the text. Tab goes between the field and the tree.
4. The list is made when another tab or another language is shown, after a save and at Reload, in the background: typing never waits. Meanwhile the places of the functions move along with what is typed. After more than 200 changes at once, such as Replace All, the list is made again by itself.
5. Which classes are folded, what was searched and Sort are remembered per file while it is open.
6. A search of more than 30 seconds is stopped, with a sentence in the panel. A language without a definition file has an empty panel with the sentence "There is no function list for this language." JavaScript (embedded) uses the one of JavaScript.
7. The definition files say with regular expressions how functions are found; they are data of the reference program, unchanged. A user's own file in `~/.config/chrono-text/functionList/`, named as the language in langs.xml, goes before ours, and so does an own overrideMap.xml there, which points a language to another file. Reload reads them again. A damaged file, or one with a wrong expression for functions or classes, counts as no file.

### The toolbar (description 20, version 17)

1. A toolbar under the menu bar, shown at first, with a line between its groups: New, Open, Save, Save All, Close, Close All, Print | Cut, Copy, Paste | Undo, Redo | Find, Replace | Zoom In, Zoom Out | Synchronize Vertical Scrolling, Synchronize Horizontal Scrolling | Word wrap, Show All Characters, Show Indent Guide | Define your language, Document Map, Document List, Function List, Folder as Workspace | Monitoring | Start Recording, Stop Recording, Playback, Run a Macro Multiple Times, Save Current Recorded Macro.
2. A button is its menu item: grey and pressed as it is, with its name and its first key in the hint. What isn't built yet is grey: Define your language.
3. A button never takes the keyboard: after a click typing goes on in the text, also when the click opened a panel.
4. In a narrow window the buttons without room, from the end, are in the menu of a button at the right end, with their names. The toolbar never makes the window wider.
5. A right click on it has "Show the toolbar", which is kept at once, and "Toolbar Settings...", which opens Window › Toolbar and menus.
6. There, at once for the whole toolbar: Show the toolbar (on); Icons: Small (the first choice) or Large; Style: Fluent (thin lines), Filled (filled shapes) or Standard (several colors, the first choice); Coloring: Complete (the first choice) or Partial, which colors one part of each icon and leaves the rest in the color of the text; Color: Default (the color of the text), Red, Green, Blue, Purple, Cyan, Olive, Yellow, the desktop's accent color, or an own color. Coloring and Color are grey for Standard, and all of them while the toolbar is hidden. A desktop without an accent color gives the highlight color of the program.
7. Full Screen, Post-It and Distraction Free Mode have no toolbar.

### The menu bar and the panels at the start (description 20, version 17)

1. Show the menu bar (on). Hidden, Alt, F10 or Alt with the letter of a menu shows it, until something is chosen or Esc; the keys of all commands keep working. The first time that Apply or OK keeps it hidden, the status bar says how to get it back. Full Screen, Post-It and Distraction Free Mode hide it in the same way.
2. Show the buttons at the right end of the menu bar (on): + for a new tab, v for the list of the open files with a tick at the active one, and x to close the tab. They never take the keyboard. In a narrow window the menus make room for them. They are hidden along with the menu bar.
3. Side panels that open again at the next start, one tick each, all off: Clipboard History, Document List, Character Panel, Folder as Workspace, Document Map, Function List. With its tick, a panel that was open when the program was left opens again at its place and size, also loose, and also when the program was left in Full Screen or another mode; the one that was in front of others at its side is in front again. It never takes the keyboard. Without its tick it stays closed, and opens at its last place when asked for. Grey: Project Panels and Panels of plugins.
4. The window with the text shows first, then the panels. Search Results never opens again by itself.

### The system tray and the sounds (Preferences › Window › Multi-instance, and Preferences › Search)

1. System tray: Nothing (the default), Minimize to the tray, Close to the tray, or Both. Minimizing or closing the window, as chosen, hides it
   and shows Chrono Text's icon in the system tray. File › Exit, and closing the last tab where that leaves the program, always end the program.
2. A left click on the icon shows the window again, maximized when it was, and the icon goes. A middle click is New and Paste. A right click
   opens its menu: Activate (shows the window), a line, New (shows the window with a new tab), New and Paste, Open... (shows the window, then
   the Open window), Find in Files... (shows the window, then Find in Files), a line, and Close Tray Icon.
3. New and Paste shows the window, opens a new tab unless the current tab is a new one that is still empty, and pastes the clipboard there.
4. Close Tray Icon takes the icon away. When the window is hidden, Chrono Text then closes the normal way, with the question about unsaved
   text; when the user keeps it open there, the window shows again, so the program never runs unseen.
5. Started with `-systemtray`, Chrono Text starts with its window hidden and its icon in the system tray. The icon then stays when the window
   shows again, until Close Tray Icon or until the program ends.
6. On a desktop without a system tray, the group System tray is not shown, `-systemtray` shows the window as usual, and the choice does nothing.
7. Sounds, on Preferences › Search: Mute all sounds (off). The program beeps (the desktop's beep) only when Find finds nothing, and when Go to Next or Previous Change
   finds no change. Muted, it never beeps. A change of the tick works at once.

### Keys in a panel

1. While a panel at a side, also a loose one, or the bar of Incremental Search has the keyboard, no key changes the text: not the keys of the Edit menu that change it, such as Cut, Paste, Undo, Delete and the line commands, not those of bookmarked lines, line endings, completion and custom texts, and not a key the user gave one of them. A field in a panel or in the bar keeps its own keys. A click in a menu or on the toolbar always works.

### Bookmarks and changed lines (the Search menu; description 17, version 2)

1. A bookmark is a blue round mark in a margin of its own between the line numbers and the text. A click there sets or clears one, and so does Toggle Bookmark for the line of the
   caret, or for each selected line. It moves along with its line. Bookmarks are kept with the open files between starts; when a file is closed they are gone. A file that is read again
   keeps them on the same line numbers.
2. Next and Previous Bookmark go to the start of that line, go round, and open a folded or hidden line. Clear All Bookmarks and Inverse Bookmarks work on the whole text.
3. Cut, Copy and Remove Bookmarked Lines take whole lines with their line endings, in the order of the text. Remove Non-Bookmarked Lines keeps the others. Paste to (Replace)
   Bookmarked Lines puts the text of the clipboard in the place of each bookmarked line, whose own line ending stays. Each is one step for Undo, which brings back the text and not the
   bookmarks of removed lines. Without a bookmark nothing happens, and the clipboard stays as it was.
4. Changed lines have a thin color at the left of the text: changed and not saved, saved since, changed back to the original, changed back to an earlier change. The colors are the
   theme's. It begins when a file is opened, also at the next start.
5. Go to Next and Previous Change go to the next block of changed lines, and go round. Clear Change History asks first, with Cancel as the default, because Undo can't go back after
   it; unsaved changes stay unsaved.
6. Preferences › Text area › Margins: Show bookmarks (on), Show changed lines in the margin (on), in the text (off). What isn't shown is kept, and the commands work.
7. In a file of 200 MB typing doesn't wait for any of it.

### What lights up by itself (Preferences › Text area › Highlighting; description 17, version 3)

1. The same word elsewhere: a word that is selected completely lights up at its other places in view. Match case (off); Whole word only (on; off: any selection within one line that
   isn't only spaces); or the settings of Find in place of both. It goes with the selection.
2. Matching tags: in HTML, XML, PHP, ASP and JSP the tag at the caret and its partner light up, with their attributes when that is on. A tag that closes itself lights up alone, and so
   does one that needs no end in HTML, such as br. Without a partner nothing lights up. In HTML capitals don't count, in XML they do. Comments, PHP and ASP are skipped, unless "comment/php/asp
   zones" is on: then the tags inside such a zone find each other. In a very large file a partner that can't be found at once isn't shown.
3. Links: an address that starts with http, https, ftp, mailto, file or a type of the user's own is underlined (on), has the link color of the theme under the mouse, with a box around it
   when that is on, and opens by a double click in the program of the desktop. Signs behind it that belong to the sentence are left out. A link to a file that is a program or a script
   opens only its folder. When nothing can open a link, the status bar says so.
4. The colors are the theme's; one that can't be seen on the background is replaced by that of the text. Only the text in view is looked at for words and links.
5. "In the other view too" (off): also in the other area of tabs (see "Two texts side by side"). "Mark all occurrences": see "Mark" below.

### Mark (the Search menu; description 22, version 21)

1. Search › Mark... (Ctrl+M, Ctrl+M; Ctrl+Shift+M stays free; the owner, 17 December 2026) opens the window of Find on its tab Mark, with the same text and options; new are Bookmark line (off) and Purge for each search (off), both kept. Buttons: Mark All (the default one), Clear all marks, Copy Marked Text, Close.
2. Mark All gives every match the color "Find Mark". Purge: first the marks of Find go, and with Bookmark line also every bookmark. With Wrap around off it goes from the caret to the end, or to the start with Backward direction; with In selection only there. The bottom line says "Mark: 12 matches in entire file", with the endings that Count has. A mistake in a regular expression gives the message of Find.
3. Clear all marks takes the marks of Find away, in the selection alone with In selection, and the bookmarks too with Bookmark line.
4. Mark All Occurrences › Color 1 to 5 marks the selected text, else the word at the caret, everywhere in the tab. Match case (off) and Whole word only (on): Preferences › Text area › Highlighting. A selection that isn't a whole word is found all the same. Mark One Occurrence marks only the selection, or the word at the caret. Both leave the selection as it is.
5. Clear Marks: Clear Color 1 to 5, and Clear All Colors, which leaves the marks of Find.
6. Jump Up (Ctrl+Shift+1 to 5, and 0 for Find Mark) and Jump Down (Ctrl+1 to 5 and 0) select the next mark of that color, open a folded part, and go on at the other end with "Wrap around" in the status bar. Two marks side by side stay two. Without a mark nothing happens.
7. Copy Marked Text: Color 1 to 5, All Colors (not those of Find) or Find Mark. The pieces in the order of the text, each on a line of its own with the line ending of the file; when one has a line break in it, a line with ---- stands between them. Letters with more than one color come once. Nothing marked: the clipboard stays as it was.
8. The colors are those of the theme ("Mark 1" to "Mark 5" and "Marked search results" in the Theme Editor), see-through; one that can't be seen on the background is replaced by that of the text. In the menu each stands in front of its name. Of several colors on a letter the last one shows; when that one is cleared, the one before it.
9. Marks move along with the text. Text typed inside a mark belongs to it, behind its end not. They are no change of the file and no step for Undo, stay in a tab that isn't active, show in both areas with a clone and in the Document Map, and go when the file is closed or read again. They are not printed.
10. A million matches are marked without a window that waits. Esc stops it, and what was marked until then stays. So does a change of the text meanwhile.

### Replace

1. Search › Replace... (Ctrl+H) opens the window of Find on its tab Replace, in the same way as Find.... It is an ordinary command
   and works in the window too. Both tabs share the search text and the options.
2. "Replace with" keeps its text and its last 10 texts, also after a restart. In the mode Extended it knows the same characters as
   "Find what". A button swaps the two texts; its small menu copies one to the other.
3. Replace: a selected match is replaced and the next one is selected; otherwise only the next match is selected, so that the first
   click shows what will be replaced. What was just put in is not offered as the next match. Each is one step for Undo.
4. Replace All: in the selection with In selection, else in the entire file with Wrap around, else from the caret to the end
   or, backward, from the start to the caret, a selected match included: the same matches that Count counts. What was put in is never searched again. One
   Undo brings back exactly the text of before. The selection covers the same text, with its new length; the caret and the
   scrolling stay.
5. Replace All in All Opened Documents asks "Are you sure?" first, with No as the default. It works on the whole of every tab,
   each with its own Undo. A tab that isn't shown yet since the start keeps its place.
6. The bottom line tells how many were replaced, that the search went on from the other side, or that nothing was found.
7. Text that the encoding of the file can't hold is not put in: "Replace: can't replace with non-ANSI text in ANSI document". In all
   opened documents such a tab is skipped.
8. A tab that is read-only in the program: Replace and Replace All are grey, and all opened documents skips it. The tooltip of the result names
   every tab with matches that was skipped, and why.
9. When the text would become larger than 2 GB, nothing is replaced, and the bottom line says so.
10. A file of 200 MB with 100,000 matches stays usable: a wait cursor shows while it takes long.

### Regular expressions

1. The search mode Regular expression works for Find Next, Count, the background of the matches and every replace button, in the Perl
   syntax of Boost.Regex. `^` and `$` match at every line, whatever its line ending. "." matches no line ending, unless
   ". matches newline" is ticked. A character is one in every alphabet: in `.`, `\w`, `\b`, `[[:upper:]]` and without Match case.
2. It searches forward only: Find Previous and Shift+Enter show a message box that says why, and Backward direction is grey. With the tick in Preferences ›
   Search it goes backward too, to the last match that ends before the caret; these are the matches that Count finds. Match whole word only is grey and
   doesn't count.
3. "Replace with" knows `$1` to `$9`, `${10}`, `$&`, `\1`, `$+{name}`, `\n`, `\r`, `\t`, `\x{20AC}`, and `\U`, `\L`, `\u`, `\l` and `\E` for
   capitals and small letters. It is the full format of Boost: `( )` group and are not put in; `?1yes:no`, `(?1yes:no)` and
   `(?{name}yes:no)` put in one text when the group matched and the other when it did not; `\(`, `\)`, `\?` and `\:` are the signs
   themselves. An unfinished group or condition ends with the text. In Normal and Extended all of these are ordinary characters.
4. An expression can match a place without text, such as `^`. Find Next puts the caret there with the tip "zero length match", and goes on
   behind it the next time. Directly behind a match, and inside a line ending of two characters, such a place doesn't count: `.*`
   matches each line once.
5. Replace All finds every match before it changes the first: what comes in is never searched, and `^` sees the old lines. When the
   search fails, the text is unchanged.
6. A wrong expression: "Find: Invalid regular expression", with the reason in its tooltip.
7. An expression that takes too long is stopped with a message and nothing is replaced: after 5 seconds, and 1 second more for every
   10 MB of text. Count runs beside the program: typing and scrolling go on, and any change or new action stops it.
8. The background takes at most 50 milliseconds; a match longer than the text around the part in view (16 KB) can be without it.
9. New text that the encoding of the file can't hold is refused, also when a code such as `\x{416}` makes it.

### Custom texts

The user's own texts, each put in by a key, the menu or a list (roadmap step 4; the owner, 15 December 2026).

1. Settings › Keyboard Shortcuts... has the section Custom, the last one, always shown. Each text has a row, in the order in which
   the texts were made: the start of its first line with something in it (at most 40 characters, "..." when there is more), in front of it a button
   with a red trash can that deletes it, and at the right its keys with × and +, as in the other sections. A click on the text, or Space on it, opens
   the window to change it; Add Shortcut under the rows makes one.
   Everything works at once, and Cancel with Discard brings every text and key back.
2. It starts with three texts: the warning triangle (U+26A0), the em dash and %date%, with Ctrl+Alt+W, Ctrl+Alt+M and Ctrl+Alt+D. They can be changed and
   deleted. Restore Defaults puts them back, at the top, and leaves the texts the user made, with their keys unless a default key needs one. Delete All Settings deletes every text.
3. The window "Custom text" has a field of several lines in the editor's font (Enter makes a new line, Tab a tab; Shift+Tab and the
   underlined letters leave it), the words below, each with a help text, the keys of the text, OK and Cancel. A word that is clicked, or chosen with Tab and
   Enter, comes at the cursor in place of a selection. OK is grey while the text is empty. Cancel changes nothing, keys included.
4. Variables, filled in when the text is put in: %date% and %time% in the format of Preferences › Regional Formats; %date_long%, the long date set there, and
   %weekday%, with the names of days and months in the language of the program; %filename%, %folder% and %path% of the current file. In a file
   that was never saved %filename% and %path% give the name of the tab and %folder% nothing.
5. Positions: <selection> becomes the text that was selected, as often as it occurs; at the first <cursor> the caret ends up, the others
   disappear. Without <cursor> the caret stands behind the text.
6. Only these words, exactly as written, are replaced, and what comes in for a word is never searched for words again.
7. A text comes at every caret, and in every row of a column selection, in place of what is selected there. One Undo takes it out. Its line
   ends become those of the file. When the encoding of the file doesn't have a character, nothing is put in and the status bar says for 5 seconds:
   Can't insert this text: the encoding ANSI doesn't have the character "—". In a tab that is read-only in the program the commands are grey.
8. Edit › Insert has, under a line, Custom Text... (without a default key) and then every text with its key. Custom Text... opens a list of the texts at the
   caret: the arrows and Enter, a click, or typing the first letters choose one; Esc closes it. Without any text it is grey.
9. The texts are kept with the settings, exactly as typed.

### Macros (the menu Macro; description 24)

1. The menu: Start Recording, Stop Recording, Playback (Ctrl+Shift+P), Save Current Recorded Macro..., Run a Macro Multiple Times... and Edit Macros..., and under a line the saved macros, each with its
   key; macros with a submenu stand in it. The first five have buttons in the toolbar. Keyboard Shortcuts › Other also has Start or Stop Recording (Ctrl+Shift+R), one command for both.
   1. Start is grey while recording, and Stop while not. Playback and Save are grey while recording and without a recording. Save makes a copy, as often as it is used.
   2. Start throws the last recording away without a question. The last recording stays until the next one, also after Chrono Text is closed.
2. While recording, the mouse pointer over the text is the arrow turned round, and the status bar says "Recording" in red, also when it is hidden otherwise; a click on it stops. While a macro is recorded or
   played, Auto-Completion shows nothing and nothing closes by itself. While a macro runs longer than a second, the status bar says "Macro running ...  (press Esc to abort)" at the place of "Recording", one text for a run of
   many times.
3. Recorded: what is typed, every key of the text area, and the commands of the menus that work on the text, the marks, the folding and the tabs, with Save, Close, Reload and the custom texts. Commands are
   recorded, never keys, so a macro still works after a change of the shortcuts. A click or a drag with the mouse is recorded as the place or the selection it leaves. Not recorded: opening a
   file, settings, and everything that opens a window, except the searches of 7. A saved macro that is run while recording is recorded as its own steps.
4. Playback is one step for Undo, in each file that the macro changes. A macro that has Undo or Redo in it isn't one step. A place behind the end of the text is the end.
5. Save Current Recorded Macro... opens the window "Save Macro" with the name and the key. The key is filled in with the first of Ctrl+M, 1 to Ctrl+M, 9 that no command
   uses; with all nine in use there is none. The user can change it or take it away. A number stays with its macro when another macro is deleted, and a freed
   number goes to the next new macro (the owner, 17 December 2026). OK is grey without a name, for a name that another macro has and for "Current recorded macro", which a sentence says.
6. Saved macros have no page in Keyboard Shortcuts, but their keys count there: a key that a macro has is named with the macro. Delete All Settings deletes them.
   1. A macro has one key at most. + asks for a key, which takes the place of the one it has; × takes the key away and is grey without one.
   2. A macro that has more keys, in the settings or in a file that is imported, keeps the first. Custom texts and commands can have
      several keys.
7. Searches are recorded with their text and every choice of the Find window: Find Next and Find Previous (by menu, key or window), Count, Find All, Replace, Replace All, those in all tabs and in files, and
   Mark. A macro searches with its own text: the texts, choices and history of the Find window stay as they are. The next step waits until a search is ready. A question, such as that of Replace in Files, is
   asked once for all runs; after No or Cancel that step is left out and the macro goes on. Select and Find, and Find (Volatile), are recorded as commands, so they take the word at the caret each time.
8. Run a Macro Multiple Times... opens a window beside the text: the macro ("Current recorded macro" first, then the saved ones), a number of times from 1 to 9999, or until the end of the file. It is grey
   without a macro and while recording. All runs together are one step for Undo in each file.
   1. Until the end stops when the caret is on the last line (going up: the first one) as a run begins or on the empty line after it, when a run stays on its line and no line went away, when it turns
      round, and when another file is in front.
9. Edit Macros... opens the window "Edit Macros", made like Keyboard Shortcuts: each macro is a section. The list at the left, about 45% of the window, shows its name, its key and the buttons × and +; the page at the right has its name and its steps. "Current recorded macro" stands first, then the saved ones in the order of the menu, those
   of a submenu under its name. The recording has the key of Playback there, in grey and without buttons. The search field finds names of macros, texts of steps and keys as the list shows them. A name without room ends in dots and has the whole name in its hint. It is grey while recording, and without a recording and a saved macro. The main window stays usable; a recording or macro
   made meanwhile comes in the list. Edit Macros and Keyboard Shortcuts are never open together: the open one closes first, with its question about changes.
   1. Each step is said in plain words, such as: Type “- ”, New line, File › Save, Find the next “cat”. Change Text (or a double click, or F2) changes a typed text, or the text of a search, in its line; for a
      replacement it opens a small window with "Find what:" and "Replace with:". The text to find can't be empty, and a wrong expression is told as in the Find window. Move Up, Move Down and Delete Step
      work on the chosen step. The last step of a macro can't be deleted, only the macro, with Delete Macro beside its name.
   2. OK and Apply put everything in use and keep it; Cancel brings back everything since the last Apply, deleted macros too. They are grey while a macro has no name, two have the same one, one is named
      "Current recorded macro" or an expression is wrong, which a sentence says, in the room between the steps and the buttons. Nothing moves for it, and the list and the steps always end on the same line.
   3. A key that another command has is asked about as in Keyboard Shortcuts. The key of a deleted macro is free at once.
   4. The steps of the recording can be changed, and it can be deleted; its name and its keys, those of Playback, are grey. What is changed is played from then on, also after a new start. The window opens with it
      when the last recording wasn't saved. The next recording replaces it. An exported file holds the saved macros only.
10. While a macro is played, keys and clicks do nothing. Esc stops it after the step it is in; what was done stays, as one step for Undo.

### User Defined Languages (the Language menu; description 47)

1. Language › User Defined Language › "Define your language..." opens and closes the editor, "User Defined Language", with a check mark while it is open. It lets the user work on in the text. "Dock" puts it at the right side of the
   main window, with a scroll bar where it doesn't fit; the next start remembers whether it was docked, not that it was open. "Transparency" makes its window see-through, where the desktop can do that.
2. At the top stand the languages: first "User Defined Language", a language without a name to try things out, which lives until the program ends, then the user's own. "Create new..." makes one from the first entry, "Save as..." from the chosen one. "Rename",
   "Remove", "Import...", "Export...", "Ignore case" and the extensions are for the chosen one. A name that exists is refused with a sentence in the window for the name; it has at most 63 characters.
3. Four tabs hold the rules: Folder & Default, Keywords Lists, Comment & Number, and Operators & Delimiters. Every change shows at once in the texts that have the language. The file is written when another language is chosen, and when the
   editor or the program closes. When it can't be written, a message says so and nothing is lost; at the end of the program the user can stay.
4. "Styler" at each kind of text chooses its colors, font, size, bold, italic and underlined in the theme in use, and for a comment, a comment line and a delimiter what may stand inside it. Each change shows at once; Cancel brings back what was there.
   "Transparent" is a color that the theme doesn't give: then the layers of the theme decide.
5. The look is in the themes, as that of every language. A theme that says nothing of it gives the standard colors. The Theme Editor shows these languages below the others, with an example made of their own words, and shows the same as Styler while both are open. Rename, "Save as..." and "Remove"
   do the same in all themes of the user; a theme that can't be written is named in a message, and the rest is done.
6. The texts are colored and folded as in the reference program, with three differences: the decimal separators Comma and Both work; fold marks below a line that ends a comment by the end of the line stand at the right line; and the last word of a text that ends without a line end is a whole word.
7. Each language is a file in the folder `userDefineLangs` of the settings, in the format of the reference program; "Open User Defined Language folder..." opens it. A file that is put there by hand is taken as an import the first time. A file that can't be read stays as it is.
   A file that the program writes has the look that the theme in use shows, so that the reference program shows the same. An imported file is kept as it came, with its mark for light or dark, until its language is changed.
8. A file has the language of the user that has its extension or its full name; when several fit, one that is made for the mode in use (light or dark) goes first, then the last one. Another mode chooses again for the open texts, unless the user chose their language. The session remembers the language of a tab by its name.
9. An import takes the colors of a file into the theme in use only when both are light or both are dark; the font and the style always. A background that is that of the normal text of the file is left out. For a name that exists the question is Overwrite, Rename or Cancel.
10. File › Import... recognizes such a file by what is in it, and File › Export... has the tick box "User Defined Languages" when there are any. The import and the export of the editor are for the languages alone; its export writes one language in the format of the reference program.
11. The last item of the submenu opens the web page with the collection of languages for the reference program, in the browser.
12. The languages of the user have no keyboard shortcuts of their own.
### Keys of the text area
The text area has none of the library's own keys: it has exactly the reference program's default table below (from
the reading chat, 14 December 2026). A key not in the table does nothing in the text area, unless a menu shortcut uses
it. Commands are named by their Scintilla names.

1. Editing: Ctrl+A SELECTALL; Del CLEAR; Ctrl+Z and Alt+Backspace UNDO; Ctrl+Y and Ctrl+Shift+Z REDO; Enter and
   Shift+Enter NEWLINE; Tab TAB; Shift+Tab BACKTAB; Insert EDITTOGGLEOVERTYPE; Esc CANCEL; Backspace and
   Shift+Backspace DELETEBACK; Ctrl+Backspace DELWORDLEFT; Ctrl+Del DELWORDRIGHT; Ctrl+Shift+Backspace DELLINELEFT;
   Ctrl+Shift+Del DELLINERIGHT.
2. Lines: Ctrl+D SELECTIONDUPLICATE; Ctrl+L LINECUT; Ctrl+Shift+L LINEDELETE; Ctrl+T LINETRANSPOSE; Ctrl+Shift+X
   LINECOPY. Edit › Line Operations › Duplicate Current Line (LINEDUPLICATE) has no key.
3. Zoom: Ctrl+Num+ ZOOMIN; Ctrl+Num- ZOOMOUT; Ctrl+Num/ SETZOOM back to 0. These work as the shortcuts of
   View › Zoom; the same keys on the main keyboard do not zoom.
4. Moving the caret, where Shift extends the selection and Alt+Shift makes a column selection:
   1. Down, Up, Left, Right: LINEDOWN, LINEUP, CHARLEFT, CHARRIGHT, each with its EXTEND and RECTEXTEND forms.
   2. Ctrl+Down LINESCROLLDOWN; Ctrl+Up LINESCROLLUP.
   3. Ctrl+] PARADOWN, Ctrl+Shift+] PARADOWNEXTEND; Ctrl+[ PARAUP, Ctrl+Shift+[ PARAUPEXTEND.
   4. Ctrl+Left WORDLEFT, Ctrl+Shift+Left WORDLEFTEXTEND; Ctrl+Right WORDRIGHT, Ctrl+Shift+Right WORDRIGHTENDEXTEND
      (to the end of the word).
   5. Ctrl+/ WORDPARTLEFT, Ctrl+Shift+/ WORDPARTLEFTEXTEND; Ctrl+\ WORDPARTRIGHT, Ctrl+Shift+\ WORDPARTRIGHTEXTEND.
   6. Home VCHOMEWRAP, Shift+Home VCHOMEWRAPEXTEND, Alt+Shift+Home VCHOMERECTEXTEND, Alt+Home HOMEDISPLAY.
   7. End LINEENDWRAP, Shift+End LINEENDWRAPEXTEND, Alt+Shift+End LINEENDRECTEXTEND, Alt+End LINEENDDISPLAY.
   8. Ctrl+Home DOCUMENTSTART, Ctrl+Shift+Home DOCUMENTSTARTEXTEND; Ctrl+End DOCUMENTEND, Ctrl+Shift+End
      DOCUMENTENDEXTEND.
   9. PgUp and PgDn: PAGEUP and PAGEDOWN, each with its EXTEND and RECTEXTEND forms.
5. A shortcut with Shift and a sign goes by the key without Shift, on the keyboard in use: Ctrl+Shift+8, never
   Ctrl+Shift+*. It is kept, exported and shown so, and runs in the menus and in the text, alone and in a pair. Keys that
   an earlier version kept with the sign are corrected when they are read, also from a file; they give way to a key
   that worked. Two ways to write one press, such as Ctrl++ and Ctrl+Shift+= on a US keyboard, are the same key. The
   defaults keep their form, and run with either. Ctrl+1 and Ctrl+Shift+1 are always two shortcuts. On a keyboard where
   a digit needs Shift, such as the French one, Ctrl, Shift and that key is Ctrl+1, in the menus, in the text and in a pair.
6. Ctrl+Shift+Up and Ctrl+Shift+Down belong to the menu (Move Up and Move Down Current Line); Ctrl+Shift+T belongs to
   File › Restore Recent Closed File, which works while the recent files list is not empty.
7. The user can change these keys (Settings › Keyboard Shortcuts...), except Esc; the table is the default.

### More than one instance (Preferences › Window › Multi-instance)

1. The group "More than one instance" has three choices: One instance (the default), Always a new instance, and Open a session in a new
   instance (and save the session automatically on exit).
2. One instance: a later start hands its files to the running window, which comes to the front, and ends.
3. Always a new instance: every start opens a window of its own.
4. Open a session in a new instance: a start whose files include a session file (by the extension of session files in Preferences › Files ›
   Opening and saving) opens a window of its own with that session. When that window closes, it saves its tabs in that session file, with the
   folders of Folder as Workspace when it has any; a new tab without a file has no place in it. When the closing is cancelled, nothing is
   saved. When the file can't be written, one sentence says so. A start without a session file goes as with One instance. The window of a
   session never takes the files of a later start.
5. `-multiInst` gives that one start a window of its own, whatever the setting.
6. Only the first window, started when no other one ran, keeps the open tabs and their unsaved changes between starts and offers Restore
   Previous Session; a later window never replaces what the first one keeps, and asks about its own unsaved text when it closes.
7. All windows share the settings file, the recent files and the session of last time; the last one to save a setting wins. A setting
   changed in one window counts for the windows opened afterwards; windows that are open keep theirs. Two windows writing at the same
   time never damage the settings file.

### Tabs between windows

1. View › Move/Clone Current Document and the menu of a tab (Move Document) have Move to New Instance and Open in New Instance, after
   Clone to Other View. Both start a new window of Chrono Text with the file of the current tab, as `-multiInst` does, whatever the
   setting of More than one instance. Move takes the tab out of this window; Open keeps it here too.
2. Both are grey when more than one tab is chosen.
3. A tab dragged out of the window and let go where no window of Chrono Text is starts a new window with its file, and leaves this one.
   With Ctrl held when it is let go, it stays here too.
4. Let go on another window of Chrono Text, the tab moves there; with Ctrl, it is in both. This works between separate programs, on X11 and
   on Wayland. Let go on its own window, or ended with Escape, nothing changes.
5. A tab with unsaved changes, and a new file that was never saved, go to another window too, by every way above. It arrives with its
   text, its file name (or "new 1"), its changed mark, language, encoding, line endings, caret and scroll position; not with its undo
   history. The unsaved text goes through the copies of unsaved changes (Preferences › Files › Startup); when the move fails, the tab stays
   where it was and nothing is lost.
   1. A new file there takes the next free number, as a new tab does: "new 2" when "new 1" is open.
   2. When its file is open there without changes, the arriving tab takes its place, with the changed mark.
   3. When its file is open there with changes of its own, the drop is refused: the tab stays in its window, and the other window says
      "notes.txt is open here with changes of its own."
   4. With Ctrl both windows hold the unsaved text, and each asks about saving it when it closes.
6. When a moved tab was the last one, the window closes.
7. On X11 the new window opens where the tab was let go, whole on that screen; on Wayland the desktop places it.
8. When the new window can't be started, one sentence says so and the tab stays.
9. A window of Chrono Text that can't take a tab refuses it, whatever the reason: a dialog box or a window with fields is open there, a tab
   with unsaved changes whose file is open there with changes of its own, or its text can't be read. Its other windows, such as Preferences and Find, take no tab and refuse it too. On another program, as on the desktop, a tab always opens a new window. The refused tab stays where it was and no new window starts. A tab leaves its window
   only when the other window has said that it has it. While a dialog box or a window with fields is open, files dropped on the main window
   are refused too; text or a folder can still be dropped on a field of the open window.

### On Windows

Everything Chrono Text can do on Linux it can do on Windows, in the way that is usual there. What Windows doesn't have isn't shown. Where nothing is said here, both are the same.

1. Words: "Recycle Bin" in place of "Trash" and "File Explorer" in place of "File Manager", in every menu, message and page.
2. Paths are shown and copied with backslashes, `C:\work\notes.txt`. Where a path is typed, both slashes count. Files with a path longer than 260 characters open, save and rename as others (other programs often can't open them), and so do links and folders of the network. In a typed or selected path %APPDATA% and the like are filled in, as $HOME is on Linux.
3. A file name that Windows keeps for itself (CON, NUL, COM1), one with a character it doesn't take, and one that ends in a dot or a space are refused with "A file can't have this name."
4. A new file has the line endings of Windows, CR LF, until Preferences › Files › New files says otherwise.
5. Saving keeps what the file had: hidden and the other attributes, the time it was made, and who may do what with it. A file that can't be replaced because another program has it open is written in place.
6. Open in File Explorer opens the folder with the file selected. Open in Terminal starts Windows Terminal, else PowerShell 7, Windows PowerShell or the Command Prompt, in the folder of the file.
7. Before Open in Default Viewer starts a program or a script, whatever Windows counts as one, a message asks first. View in a browser finds the browsers through Windows.
8. Preferences › Files › File types says which extensions open with Chrono Text, for this user, with a tick box for each language and each extension.
   1. Left the languages: a tick box ticks or unticks all extensions of the language that can be ticked, and a half tick means some of them. Extensions that are gray don't count for that while others can be ticked. A language of which all extensions are gray is gray too, and no click changes it: ticked when all of them were given to Chrono Text in Windows, else not. It can still be chosen, to see its extensions. Right the extensions of the chosen language, each with its own tick box and the program that opens it now. An extension of several languages is one and the same tick everywhere.
   2. Under them three buttons for all languages at once. "Select all" ticks everything that can be ticked, except .bat .cmd .vbs .js .reg .hta .py .pyw .url .html .htm: Windows runs those or opens them another way, so they stay as they are; the user can still tick each of them, or their language. "Select none" removes all ticks. "Select unused" ticks every extension that no program was chosen for yet, and leaves the other ticks.
   3. Only Apply and OK make it real; Cancel changes nothing. A ticked extension opens with Chrono Text. An unticked one goes back to the program it had before; when that is gone or there was none, Windows decides. Only what the user ticked or unticked changes, and only looking changes nothing.
   4. What the user chose in Windows itself always wins: such an extension is gray, with the program beside it, and is ticked when the choice was Chrono Text. Below the extensions stands an explanation, only when at least one of the chosen language is gray for that reason: why it can't be changed here, and how to choose Chrono Text in Windows, with the first gray extension that opens with another program as the example and the words that Windows 10 and Windows 11 show. When every gray extension already opens with Chrono Text, it only says why it can't be changed here. It is always visible: a long list of extensions scrolls. The button "Default apps in Windows..." opens the page of Windows where it can be changed. Back from there the page shows the new state, and ticks not yet applied stay.
   5. An extension that Windows opens with Chrono Text only because no other program offers itself is not ticked and says "no program chosen yet".
   6. Where Chrono Text isn't installed all tick boxes are gray, and a sentence says why, without the explanation. When Windows refuses a change, a sentence says so. The page has no Restore Defaults.
9. Printing uses the print window of Windows, which blocks the program as every dialog box does. A cancelled print sends nothing. A printer that makes a file asks for its name; closing that window is a cancel, without a message.
10. The accent color of the toolbar icons is that of Windows and follows it at once.
11. The settings, themes and kept tabs are files in one folder of the user, never in the registry.
12. One setup, `chrono-text-<version>-x64-setup.exe`, installs Chrono Text for everybody on the computer (an administrator has to agree) or for this user only. It needs Windows 10 version 1809 or newer, brings Microsoft's C++ runtime along and installs that only where it is missing or older, and asks whether a shortcut goes on the desktop (no at first). Uninstalling asks to close Chrono Text when it still runs, takes away all that the setup made, and gives the extensions that the user who uninstalls ticked back to the programs they had before; the settings of the user stay. An update leaves the ticks as they are.
13. After the setup Chrono Text is in "Open with" and in "Default apps" of Windows, for every extension of every language it knows. Neither the setup nor a start of the program changes what opens what: only the user does, in Preferences or in Windows.
14. Check for Update downloads the setup of the new version, checks its fingerprint, starts it and closes the program. The setup offers to close every Chrono Text that still runs; texts that aren't saved come back, as after a log out, and a window that keeps no copies (More than one instance) asks about them first.
