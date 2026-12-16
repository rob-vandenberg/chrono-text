# Status of Chrono Text

Version 0.2.100: the window holds documents in tabs, each with a text area that has the reference program's default
keys. New, Open, the saves and the closes of the File menu work, with their questions; the title shows the file's
full path. The File menu shows a file in the file manager, in a terminal or in its default program, renames it and moves it to the trash. It prints, also to PDF, with line numbers, a header and a footer. It can keep the old version of a file at every save, opens files of more than 2 GB, and opens what is dropped on the window. It saves and loads sessions, and Restore Previous Session brings back the tabs of last time. It keeps the recent files list, files changed or deleted by another program are noticed, and
files given at start (or to a second start) open in tabs. Exit keeps every tab, unsaved changes included, for the
next start. Files are read and saved in their own encoding, which the Encoding menu shows and changes. Each tab has a language,
recognised from the file or chosen in the Language menu and coloured by the theme. The status bar shows the
language, length, position or selection, line endings, encoding and typing mode. Edit › EOL Conversion converts a tab's line endings. Columns are selected with Alt and edited on every row, and Ctrl + click adds carets; Begin/End Select works in both forms, and the Column Editor inserts text or numbers on every row. Menu items without behaviour yet are greyed out. The window shows the application icon, and the program can be built into `.deb` and `.rpm` packages.
The text shows line numbers; Settings › Theme Editor... changes the colors and fonts of a theme: click on a sample text, and every tab shows it at once. The signs, the links and the lists of Chrono Text itself have their colors there too. The sample shows them all: the margins, the signs, the marks, the list and the box. Own themes are made, renamed, imported, exported and deleted there too. Settings › Text area chooses the theme, the caret, the current line, the vertical edge and
the space around the text. Settings › Editing chooses what typing, selecting and copying do, and the indentation, also per
language. Settings › Languages adds keywords and file extensions of your own to a language. Settings › Files › File types chooses which kinds of files the desktop opens with the program, and the settings can be kept in another folder, such as a shared one. Words and search results can be marked in six colors, to jump to, copy and clear. Brackets that belong together light up. What does not work yet is grey there.
A right click on the status bar chooses which of its fields show; a left click on one opens its menu, or changes INS and OVR.
The Search menu also has Incremental Search in a bar, Select and Find, Go to..., the brackets that belong together, and characters by their number.
Bookmarks and changed lines show in margins beside the line numbers, with commands to go to them.
The same word elsewhere, matching tags and links light up by themselves; a double click opens a link.
Find All lists its results in the panel Search Results, the first panel that can be docked or pulled loose.
Find in Files searches a folder, with filters for the names, beside the window. Replace in Files changes them, safely. The Edit menu indents, sorts, splits, joins and trims lines and changes the case of letters; it also comments lines, inserts date and time, opens or searches what is selected, and makes a tab read-only. The same word can be selected at every place at once, and new lines are indented while typing. Two panels at the side show the characters of an encoding, and every text that was copied. While typing, a list offers the functions of the language and the words of the text, a box shows the parameters of a function, and brackets, quotes and tags can close by themselves. The View menu shows symbols for what can't be seen, wraps long lines, folds parts of the text, hides lines, has a full screen, a Post-It and a mode without distraction, and follows a file that grows. Tabs can have a color, stand in several rows or in a column at the side, or be hidden; they have a menu, Ctrl+Tab shows a list of them, and a small picture shows the text of another tab. Two texts stand side by side or one below the other, also the same text twice, and scroll and zoom together when you want that. Two more panels show the open files in a list, and the whole text very small. A third one shows folders with their files, and keeps up with the disk. A fourth one lists the functions and classes of the text, for 46 languages and formats. A toolbar has the commands used most, in three styles of icons. The menu bar can be hidden, and side panels can open again at the next start.
Search › Replace... replaces one match, all, or all in every tab, each with Undo.
Search › Find... finds and counts text, with options, and shows all matches; Find Next and Find Previous work without its
window too. Settings › Search chooses how it starts. Regular expressions work in both.
Custom texts, with variables such as the date, come in by a key, by Edit › Insert or from a list at the caret; they are made in
Settings › Keyboard Shortcuts... › Custom.
Every menu text can be translated and changes at once with the language; only US English is carried yet.
The window and menus use the Chrono palette (Light, Dark, Follow the system), Noto Sans 10pt and the UI scaling.
The window remembers its size and place, and only one Chrono Text runs per person.
The menu Help holds About (F1), which opens the shared About box.
Alt goes from the text to the menu bar and back, and shows the underlined letters of the menus only then.
Ctrl+Alt++, Ctrl+Alt+- and Ctrl+Alt+0 change the UI scaling. Settings › Preferences... opens the Settings window, with
the General section (language, theme, UI scaling and factory reset), the Localization section (which the numbers in
the status bar follow), the sections Text area, Editing, Window, Files, Search, Languages and Printing. Settings › Keyboard Shortcuts... opens a window of its own with every command, divided over
sections by menu. A search field in each finds settings, or commands and keys, and both windows work with the keyboard
alone. File › Import... and Export... bring the settings, the shortcuts with the custom texts, and own themes to another computer or back after a factory reset, each in a file of its own; a shortcuts file of the reference program is taken too. Menus and dropdown lists open inside their window when they fit there.
