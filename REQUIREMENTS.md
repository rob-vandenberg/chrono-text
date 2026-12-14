# Requirements of Chrono Text

What the program must do (G-36). Read first in every chat.

## Purpose

Chrono Text is a text editor for Linux: a cleanroom implementation of the reference program, an established text
and source-code editor for Windows.

1. The reference program's behaviour is the requirement: what it does, shows and offers, Chrono Text does too.
2. Cleanroom: Chrono Text is written from the reference program's behaviour only, never from anybody's source code.
3. Platform: Linux.

## Features

The detailed features are worked out with the owner in brainstorms, and added here one by one.

### The main window

1. The window is titled "Chrono Text" and holds a text area (Scintilla) below the menu bar. Text can be typed,
   selected and edited in it.

### Menus

1. The menu bar holds File, Edit, Search, View and Encoding, in that order. Each menu holds the items of the reference
   program's menu of the same name in its default English form: the same texts, underlined letters, separators,
   submenus, order and default shortcuts.
2. The items that only make sense on Windows are replaced (the owner, 14 December 2026): "Explorer" becomes "File
   Manager" (also in Edit › On Selection); "cmd" and "PowerShell" become one item "Terminal"; "Move to Recycle Bin"
   becomes "Move to Trash"; "Read-Only Attribute in Windows" becomes "Read-Only Permission", which changes the file's
   write permission; the browsers Edge and IE are left out. The item that names the reference program names Chrono
   Text instead.
3. The recent files list and "Restore Recent Closed File" are not in the File menu yet.
4. An item whose behaviour is not built yet is shown greyed out (the owner, 14 December 2026). An item whose behaviour
   already works is enabled (the owner, 14 December 2026): File › Exit, and the items the text area already does by
   itself: Edit › Undo, Redo, Cut, Copy, Paste, Delete, Select All, Convert Case to › UPPERCASE and lowercase, and
   View › Zoom › Zoom In, Zoom Out and Restore Default Zoom.
