# Development log of Chrono Text

Append-only: one entry per finished task.

## 0.0.1 (14 December 2026)

The project folder prepared: rules, settings, delivery scripts, licence, requirements and document skeletons.

## 0.0.2 (14 December 2026)

The first window: the five menus of the reference program as description 01 lists them, with the Windows items
replaced (D-001), and a Scintilla text area. Scintilla 5.7.0 and Lexilla 5.6.0 added unchanged in `third_party/`.

## 0.0.3 (14 December 2026)

The text area has the reference program's default key table instead of the library's own keys; Cut, Copy and Paste
also work with Shift+Del, Ctrl+Insert and Shift+Insert.

## 0.0.4 (14 December 2026)

The application icon in the window and the taskbar, and the packaging: a builder image, the program folder, the
desktop entry, the app description and the `.deb` and `.rpm` recipe, with the package's own checks.

## 0.0.5 (14 December 2026)

Multi-language support: every menu text is marked for translation and set again at once when the language changes,
the template `translations/chrono-text.pot`, and the US English file built into the program.

## 0.0.6 (14 December 2026)

The Chrono theme, fonts and UI scaling (stages B and C of the changelist, delivered together because the scaling
style draws the theme's parts): the palette in both themes with Follow the system, `--dark` and `--light`, Noto Sans
10pt, the scaling files copied from Chrono IP Scanner, the icon sets and CMessageBox.

## 0.0.7 (14 December 2026)

The main window keeps its size and place at 100% and its maximized state, is at least 320 x 180, and a second start
brings the running window to the front.

## 0.0.8 (14 December 2026)

The menu "?" with About and F1, opening the shared CAboutBox with the program's name, version, icon and licence.

## 0.0.9 (14 December 2026)

The room around menu bar items and menu rows now scales with the UI scaling, like every other control (a change to
the copied scaling style); `LICENSE` is the shared licence file, which the About box shows.

## 0.0.10 (14 December 2026)

Keys of the UI scaling: Ctrl+Alt++ (or Ctrl+Alt+=) and Ctrl+Alt+- change the scale by 5%, Ctrl+Alt+0 resets it to
100%; each change is stored at once.

## 0.0.11 (15 December 2026)

Documents in tabs: New, Open, Save, Save As, Save a Copy As, Save All, Close, Close All and the Close Multiple
commands, with the save question (three and five buttons), the tab icons, pin and close buttons, and the window title
with the full path. Files are read and written as UTF-8 until the encodings come.

## 0.0.12 (15 December 2026)

The recent files list in the File menu (with Restore Recent Closed File, Open All Recent Files and Empty Recent Files
List), the questions for a file changed or deleted by another program, Reload from Disk, and the files given at start,
also handed over by a second start.

## 0.0.13 (15 December 2026)

The open tabs and their unsaved changes are kept between starts (decision 12): Exit no longer asks, a backup is
written every 7 seconds when something changed, and the next start shows every tab again.

## 0.0.14 (15 December 2026)

Encodings: files are read in the encoding found (BOM, declaration, valid UTF-8, uchardet, UTF-16 LE, ANSI as
Windows-1252) and saved in it; the Encoding menu works, with its radio mark, the reading again in a character set and
the Convert to items; Enter inserts the file's own line ending. The packages depend on the system's uchardet.

## 0.0.15 (15 December 2026)

The status bar: the language, the length and lines, the position or selection, the line endings, the encoding, and
INS or OVR, for the current tab.

## 0.0.16 (15 December 2026)

Languages: the Language menu with every built-in language, recognition by extension, file name and first line, the
language's long name in the status bar, and the choice kept through Save As and restarts. The program ships
`langs.xml`. Colouring follows with step 3.

## 0.0.17 (15 December 2026)

An opened file takes the place of a lone unchanged new tab, as the reference program does (the corrected description
02a section 2.10).

## 0.0.18 (15 December 2026)

The packages build again: the container build copies the `data` folder with `langs.xml`.

## 0.0.19 (15 December 2026)

Themes, stage 1: the program ships the 23 theme files and reads their format; the user's own theme files win.

## 0.0.20 (15 December 2026)

Themes, stage 2: the text is coloured by the theme, with each language's lexer, keywords (plus the theme's extra
words), sub-styles and properties; missing fonts become Noto Sans Mono.

## 0.0.21 (15 December 2026)

Themes, stage 3: the current line, selections, carets, fold margin and white space get the theme's colours; the text
area follows Light, Dark and Follow the system with the light-mode and dark-mode themes.

## 0.0.22 (15 December 2026)

Themes, stage 4: the user's own extensions in the theme decide a file's language first.

## 0.0.23 (15 December 2026)

EOL conversion: Edit › EOL Conversion converts every line ending in the current tab, as one undo step; the tab's own
line ending is greyed out, and it is kept between starts.

## 0.0.24 (15 December 2026)

Column editing, stage 1: column selections with Alt and the mouse or Alt+Shift and the keys, into virtual space;
typing, Backspace, Delete, copy, cut and paste on a column; a column turns into carets on the moving keys; several
carets with Ctrl + click.

## 0.0.25 (15 December 2026)

Column editing, stage 2: Begin/End Select and Begin/End Select in Column Mode, with their check marks and greying,
and the Column Mode Tip.

## 0.0.26 (15 December 2026)

Column editing, stage 3: the Column Editor inserts a text or numbers (decimal, hex, octal, binary, with increase,
repeat and leading zeros or spaces) on every row, and keeps its values between starts.

## 0.0.27 (15 December 2026)

The tab state icons follow light and dark: in dark mode a light grey pencil for unsaved changes and no icon for a
saved tab, switching at once.

## 0.0.28 (15 December 2026)

The Settings window, stage A: the shared classes CSectionsWindow, CSettingsSection and CSettingsWindow. No menu opens
it yet.

## 0.0.29 (15 December 2026)

The Settings window, stage B: Settings › Preferences... opens it, with the General section and a factory reset that
restarts the program. The shared classes no longer name Chrono Text or use its headers.

## 0.0.30 (15 December 2026)

Buttons, fields and number boxes keep their outline above 100%: `theme_painter.cpp` mapped a control's rectangle by its
edges while `scaled_style.cpp` lays it out by the middles of its pixels, so the outline fell just outside the control.
Only languages with a translation are shown or chosen as the default. A factory reset was tried in the built program
from start to finish.

## 0.0.31 (15 December 2026)

The Settings window, stage C: the Keyboard shortcuts section. Every working command, menu or text area, can have any
number of keys, and no key belongs to two commands.

## 0.0.32 (15 December 2026)

The Settings window, stage D: the Appearance section, where the colors of the text are chosen for light and for dark
mode. A theme no longer leaves colors behind in the next one. The factory reset's warning says what is kept.

## 0.0.33 (15 December 2026)

The Settings window, stage E: the Localization section, made for every Chrono program. Chrono Text shows it without
using its settings.

## 0.0.34 (15 December 2026)

The Settings window, stage F: the search field, with matching words highlighted and commands found by name or key.

## 0.0.35 (15 December 2026)

Every part of the program is Noto Sans 10pt: the menus and other parts had the desktop's own font, because setting the
style brings those fonts back. PgUp and PgDn no longer move the slider of the UI scaling, and Before and After of the
currency position stand in one row.

## 0.0.36 (15 December 2026)

Keyboard shortcuts is divided over sub-sections by menu. The Settings window has keys of its own, which the user can
change, for its search field and for the previous and next section; the sidebar has the focus after them, and Tab follows
the screen. Preferences... has the key Ctrl+,.

## 0.0.37 (15 December 2026)

Alt goes to the menu bar and back, and the menus' letters are underlined only then. The menu "?" is named Help. The
current tab has its own background. In the Settings window the page starts level with the search field, and the keys of
the UI scaling work there too.

## 0.0.38 (15 December 2026)

The pin and close buttons of tabs that are already open follow a change of the UI scaling. Their icons did, but the
widget that holds them kept its size.

## 0.0.39 (15 December 2026)

The sections of the status bar never overlap. In a narrow window they give up room in a fixed order: blank space, the
language, short forms with only the numbers, and at last whole sections. A tooltip shows the full text of a shortened
one.

## 0.0.40 (15 December 2026)

Appearance has sub-sections in the Settings window: Colors, Caret and lines, Margins, Highlighting and Special
characters. New in the text area: line numbers, the vertical edge, the space around the text, and the choices for the
caret, the current line and the color of selected text. Settings whose function comes later are grey.

## 0.0.41 (15 December 2026)

The status bar has no fixed widths anymore: every section is as wide as its own text plus an equal share of the room that
is left, and an empty one leaves no gap. The encoding has a short form too, and a change of language is followed at once.

## 0.0.42 (15 December 2026)

A thin line stands between the sections of the status bar. In Settings the line numbers have "Dynamic width" and "Constant
width" without a label, and labelled fields under one another start at the same place.

## 0.1.43 (15 December 2026)

Settings has the section Editing: carets, scrolling, copying a whole line, dragging, the characters of a word, and the
indentation, general and per language. A tab is 4 wide instead of 8. The numbers in the status bar follow Localization, and
the lines between its sections are stronger. Restore Defaults is grey on a page that is grey as a whole.

## 0.1.44 (15 December 2026)

The page Completion of Settings › Editing is named Auto-Completion, and its matched pairs have a field for the opening and
one for the closing character.

## 0.1.45 (15 December 2026)

Find, the first of three versions of Find and Replace: the window, Find Next and Find Previous, Normal and Extended, Count,
and a background for all matches; Settings › Search. Measured with a text of 200 MB: a search that finds nothing takes
0.04 seconds forward with Match case and 0.3 without, 1.0 and 1.3 backward; counting 106,383 matches takes 0.4 seconds in
all, and holds the program up for 51 milliseconds at most. The frame of a group box lost its right or bottom line at some
scalings; it stays inside its box now.

## 0.1.46 (15 December 2026)

The status bar can be clicked: a menu with a tick box for each field, the menus of the language, the line endings and the
encoding, INS and OVR by a click, and a help text on them. The menu bar's own menus are opened, so there is nothing to keep
the same.

## 0.1.47 (15 December 2026)

After a restart a tab was scrolled sideways when its caret was not at the start of a line: the caret was put back while the
text area was still narrow. Now each tab keeps its selection and the part in view, and they are put back once the area has
its real size.

## 0.1.48 (15 December 2026)

Every menu, submenu and dropdown list opens inside its own window when it fits there: up, to the left or both when needed. Qt
looks only at the edges of the screen. One shared class does it for the whole program, on X11 and on Wayland.

## 0.1.49 (15 December 2026)

Search › Replace... works: Replace, Replace All and Replace All in All Opened Documents, in the modes Normal and Extended, each with
Undo. 100,000 replacements take about a second in a file of 200 MB. The status bar counted the length at every change of the
text, which made them four times as slow; it now does so once before each painting.

## 0.1.50 (15 December 2026)

Regular expressions in Find, Count, the background and every replace button, with Boost.Regex 1.93.0 without the rest of Boost. Its
questions about letters are answered by Qt, so that every alphabet works without another library. An expression that never ends is
stopped by a clock. Replace All changes the text only after every match was found. Without Wrap around, Count and Replace All
include a selected match, and a text that is too long for a field gives a warning.

## 0.1.51 (15 December 2026)

The replacement of a regular expression has the full format of Boost, with groups and conditions, as the reference program.

## 0.1.52 (15 December 2026)

Custom texts: the user's own texts with a key, variables and places for the selection and the caret, in Settings › Keyboard shortcuts ›
Custom, in Edit › Insert and in a list at the caret. The shared page learned rows that the user makes. A list of links in
Qt marks no link when Tab reaches it; the window does that itself. The translation files hold every text of the program again.

## 0.1.53 (15 December 2026)

The Settings window stays above the main window: it was a plain window, which gets no parent on X11, and is now a dialog with the
buttons of a window. Settings › Preferences... brings it back when it is minimized. In the sub-section Custom a red trash can stands in front of each
text, and the button under the rows is called Add Shortcut. Two tests still expected the Settings window without Custom.

## 0.1.54 (15 December 2026)

The section Window of Settings: how the tabs look, their buttons, what closes a tab, the status bar and the title bar. By default only the active tab
and the one under the mouse show their buttons. A window no longer opens a title bar higher at every opening on X11: its place was given as
that of its content.

## 0.1.55 (15 December 2026)

The section Files of Settings: what comes back at the start, where Open and Save start, watching files, the encoding, Save All, how a new file starts,
and the recent files. Copies of unsaved texts are written whatever the settings, so that a crash never loses them. Save All asks first, as the
reference program does. Log out was tried with a session manager made for it, on a private X11 screen: one question, and Cancel stops it.

## 0.1.56 (15 December 2026)

The sections Languages and Printing of Settings: which languages the Language menu shows, in submenus or in one list that scrolls, and the backslash in SQL.
Printing is grey. A file that is reloaded keeps the lines in view and the caret. The roadmap has new step numbers: step 9 is Styles.

## 0.1.57 (15 December 2026)

The settings that were still missing: what works already works, the rest is grey until its step. Open and Save As know the file types of the languages, and
"Append extension" is on by default. Searching backward with a regular expression is possible. Smoother letters were left out: Qt draws the same pixels with and
without it. The list of languages fills its page.

## 0.1.58 (15 December 2026)

Settings › Appearance › Styles works for colors and fonts. The user's copy of a theme is the shipped file with only the changed values replaced, so it stays a theme
file as the reference program writes it. A change shows in 40 tabs of 10 MB within 5 milliseconds, because the texts are not read again. Delete All Settings deletes
the changes to the themes too. Next: keywords and extensions.

## 0.1.59 (15 December 2026)

Clearer names in Settings, after the owner's check of 0.1.58: "User-interface theme" and "User-interface scaling" on General, Text area in place of Appearance, Theme in
place of Colors, and Edit theme in place of Styles. Edit theme always changes the theme in use. The header of a group in the sidebar is never selected: the list selected
the row after the program had moved on to the first sub-section.

## 0.1.60 (15 December 2026)

The Theme Editor, Settings › Theme Editor..., in place of the page Edit theme: a window with the languages in the sidebar and a sample text per language on which the user
clicks what to change. All open tabs show the edited theme live; Cancel undoes everything since the last Save. Samples and plain names for 24 languages.

## 0.1.61 (15 December 2026)

The user's own themes in the Theme Editor: Save as New Theme, Delete Theme, Import and Export. What a part can never have is no longer shown there. Selected text keeps
the color of the theme when text was selected in another window, and its text color follows its setting.

## 0.1.62 (15 December 2026)

The Theme Editor has the theme at the top right, with New, Rename and Delete beside it, and its search finds languages by the names of their parts.

## 0.1.63 (16 December 2026)

Settings › Languages has the user's own keywords and extensions for each language, beside the list; they count with every theme. The Theme Editor has OK, Apply and Cancel, as the
Settings window has.

## 0.1.64 (16 December 2026)

Every language has a sample and plain names in the Theme Editor. A text with HTML, PHP, ASP or JSP has the colors of all of them and of the JavaScript inside it. The window for a new theme
says what it is a copy of, and Delete All Settings names more of what goes.

## 0.1.65 (16 December 2026)

Markdown, Dart, Zig and F# are languages of their own, colored in every theme without a change of the theme files. MS-DOS Style has its own font. In the Theme Editor the sentence above a
sample stands in the frame of the sample.

## 0.1.66 (16 December 2026)

Settings has Import... and Export... for all settings in one file, themes, own keywords and shortcuts included. An import shows at once and counts with Apply or OK. The question of Delete All
Settings can export first.

## 0.1.67 (16 December 2026)

A dot marks a tab with unsaved changes, a saved file has no icon, and inactive tabs have no room for buttons they don't show. The buttons of Settings and of the Theme Editor never touch, and
an export names the damaged themes it leaves out.

## 0.1.68 (16 December 2026)

In the Theme Editor a dropdown above the look of a part holds every part of the language, those of the sample first; it takes the place of the list under "More...". The samples have larger numbers.

## 0.2.69 (16 December 2026)

The first part of the Search menu: Select and Find, Find (Volatile), Incremental Search, Go to..., the two commands of the brackets, and Find characters in range. In the Theme Editor what every sample has stands behind the parts of the language, and the tick boxes of all styles have two columns.

## 0.2.70 (16 December 2026)

Bookmarks with their commands and margin, and the marks of changed lines in the margin or in the text.

## 0.2.71 (16 December 2026)

The same word elsewhere, matching tags and links light up by themselves, with their settings. Step 10 of the roadmap is done.

## 0.2.72 (16 December 2026)

The panel Search Results with its menu and keys, the two Find All buttons, and the docking for this and later panels.

## 0.2.73 (16 December 2026)

Find in Files with its filters, its small window with Cancel and its settings. The list shows up to 2,000 bytes of a long line.

## 0.2.74 (16 December 2026)

Replace in Files. Step 11 is done.

## 0.2.75 (16 December 2026)

The Edit menu: Indent, Convert Case, Line Operations and Blank Operations. A save keeps the access rules and the other attributes of a file.

## 0.2.76 (16 December 2026)

The Edit menu: Comment/Uncomment, Insert, Copy to Clipboard, On Selection, Paste Special, Read-Only and Read-Only Permission. The settings for the inserted date and for the search engine work.

## 0.2.77 (16 December 2026)

The Edit menu: Multi-select, automatic indent, and selecting between two characters, with their settings. A file without write permission can be changed everywhere; only saving it fails.

## 0.2.78 (16 December 2026)

The Character Panel and the Clipboard History, the first panels at the side: they share it with tabs. Multi-select Next first selects the word alone. A text in Windows-1258 no longer loses its last letter when it is opened.

## 0.2.79 (16 December 2026)

Auto-Completion: a list with functions, words or paths at the caret, the parameters of a function, and signs and tags that close by themselves, with all their settings. The Edit menu, step 12, is done.

## 0.2.80 (16 December 2026)

The first part of the View menu, how the text is shown: Show Symbol, Word wrap, folding with its margin, and Hide Lines, with their settings and their colors in the Theme Editor.

## 0.2.81 (16 December 2026)

The second part of the View menu: Full Screen, Post-It, Distraction Free, Always on Top, View Current File in, Summary and Monitoring. Text Direction stays grey: the text area can't do it on Linux. Tried with a window manager under X11 and Wayland.

## 0.2.82 (16 December 2026)

The third part of the View menu, the tabs: the submenu Tab with five colors, the menu of a tab, several rows, a column at the side, hidden and large tabs, the longest name, the list of Ctrl+Tab, and the small picture of another tab's text.

## 0.2.83 (16 December 2026)

The fourth part of the View menu, two texts side by side: a second area of tabs, the same text in both, a line between them that can be dragged and turned, scrolling and zooming together, and both areas back at the next start.

## 0.2.84 (16 December 2026)

The fifth part of the View menu: the Document List, with a menu for several files at once, and the Document Map, with its preview. Typing is as fast with the map as without it, also in a file of 60 MB. More tests with two areas: searching, replacing, Go to, the status bar, read-only and monitoring.

## 0.2.85 (16 December 2026)

Folder as Workspace: a panel with folders and their files, read in the background, that follows what changes on disk and never changes anything there itself. The setting for links to folders works. Delete in a panel no longer reaches the text.

## 0.2.86 (16 December 2026)

Function List: the classes and functions of the text in a panel, found in the background with the definition files of 46 languages and formats. Every definition is tried on a small sample of its language. Typing is as fast with the panel as without it, also in a file of 60 MB.

## 0.2.87 (16 December 2026)

The toolbar, with 32 buttons and our own drawings for each in three styles, its settings, and a menu for what doesn't fit. While a panel has the keyboard no key changes the text any more. File › Open Containing Folder › Folder as Workspace works.

## 0.2.88 (16 December 2026)

The menu bar can be hidden and comes back with Alt or F10; at its right end are buttons for a new tab, the list of open files and closing the tab. Side panels that were open can open again at the next start. With this the View menu is done, except Text Direction and the Project Panels.

## 0.2.89 (16 December 2026)

The File menu, first part: a file in the file manager, a terminal or its default program, Rename and Move to Trash. A renaming can never replace a file, because the disk itself refuses it. The bar of Incremental Search now has the same protection as the panels: no key there changes the text.

## 0.2.90 (16 December 2026)

Sessions: Load Session, Save Session, the extension for session files, and Restore Previous Session, which also works when the files of last time aren't reopened at the start. No tab that is open changes by any of them.

## 0.2.91 (16 December 2026)

Printing: Print..., Print Now and the settings of Printing. The pages are laid out row by row from only what the next rows need: 10 MB of source code takes 23 seconds to a PDF file, 10 MB in one line 7 seconds, without more memory and without a frozen window. The packages now need the library of the print system.

## 0.2.92 (16 December 2026)

Backup at every save, the limits of large files, and dropping files and folders on the window. A file of 2.1 GB opens in 8 seconds, can be changed and is saved right. Opening any file now takes less memory, because Undo no longer keeps a copy of the text that was read.

## 0.2.93 (16 December 2026)

File types: which kinds of files the desktop opens with Chrono Text, per language. The settings can be kept in another folder; they are copied at the next start, and a folder that is gone never loses them. With this the File menu and its settings are done.

## 0.2.94 (16 December 2026)

Mark: a tab in the Find window, five colors for words and selections, jumping to marks, copying and clearing them. A million marks take about two seconds, and the window works meanwhile. A new test goes through all pages of the Settings window at 100% and 150%. This is the last of steps 10 to 15.

## 0.2.95 (16 December 2026)

A bracket at the caret and its partner light up, with the indent guide between them; a bracket without a partner lights up in the color of an error. In 200 MB typing is as fast as before. The two items for the direction of the text are gone from the View menu.

## 0.2.96 (16 December 2026)

Keyboard Shortcuts is a window of its own, opened from the Settings menu between Preferences and the Theme Editor. All keys and custom texts stay as they were. Both windows can be open together, and each searches, saves and asks for itself. The list of sections is now exactly as wide as Import and Export below it when those need more room.

## 0.2.97 (16 December 2026)

Export and Import in the File menu. The settings, the shortcuts with the custom texts, and each theme have a file of their own; Preferences and Keyboard Shortcuts each write and read their own one. Files of earlier versions still count. A shortcuts file of the reference program is recognized and adds its keys. A test exports everything, deletes all settings, and gets everything back.

## 0.2.98 (16 December 2026)

A part of the text area without a color of its own has the color of normal text. Before, the line numbers got a gray of the desktop, and the fold signs and the marks of changed lines kept the color of the theme before. The braces, the five marks and the marked search results can be changed in the Theme Editor. Localization has only Date, Time and the two separators of numbers. No page of the settings windows gets a scroll bar at the bottom any more, also with a wider font or longer words. Window has Toolbar and menus first.

## 0.2.99 (16 December 2026)

Nine parts that no theme had a color for are in the Theme Editor: the bookmark sign, the arrows at hidden lines, the line below folded lines, links, the Auto-Completion list and its chosen line, the box with the parameters and its current parameter, and text typed with an input method. A theme that doesn't have them looks as before, and only a color that the user chooses comes into the theme file.

## 0.2.100 (16 December 2026)

The samples of the Theme Editor look as the text area does, with all margins, indent guides and brackets. That of All languages shows everything a theme colors, up to the Auto-Completion list and the parameter box, and scrolls by itself. A click on anything chooses its part.

## 0.2.101 (16 December 2026)

Every color in the Theme Editor has a tick box of its own. Off means that the color isn't there: a background is transparent and shows what is behind it, such as the line with the caret behind a bracket, and the selection, the carets and the vertical edge get the standard color of the program. The color stays in the theme file for later. The button of a color has its code and a circle, and shows the resulting color while it is off. The setting for the text color of selected text went from Preferences to its box in the Theme Editor.

## 0.2.102 (16 December 2026)

The search field and the list of sections in Preferences, Keyboard Shortcuts and the Theme Editor are one. The cursor is in the field when the window opens, after a click on a section and after PgUp or PgDn, so typing always searches; Up, Down, PgUp and PgDn move the blue bar. The text in the field and the place of its cursor stay when the section changes. Tab goes from the field to the page.

## 0.2.103 (16 December 2026)

Every command in Keyboard Shortcuts can have a shortcut of two keys in a row, such as Ctrl+K, Ctrl+T. The status bar says when the program waits for the second key. The window that asks for a key shows the keys as they are pressed, needs OK, and says at once what is in the way. No default key changed. The test of the Theme Editor is divided over two files.

## 0.2.104 (16 December 2026)

Keyboard Shortcuts › Import... has a menu: a file, or the ready-made shortcuts of another editor. The shortcuts file of that editor can be imported too, there and with File › Import...: it adds to the shortcuts in use, and a message says what was taken over and what wasn't, and why. Shortcuts of the text area with Shift and a sign, such as Ctrl+Shift+., now work.

## 0.2.105 (16 December 2026)

Import... in Keyboard Shortcuts opens the file window at once, without a menu. Below the kinds of files stand two choices, there and in File › Import...: whether the keys of the file win over those in use, and whether all shortcuts are cleared first. After every import of shortcuts a message says how many were taken over, what wasn't and why, and which commands lost their key. In the Theme Editor the margin of the fold signs has one color, a click beside a sign chooses the margin, and the bar of the changed lines is easier to click on. Every sample has its longer number in view. The circle in the color buttons is larger, and text selected at more places is less bright in DarkModeDefault.

## 0.2.106 (16 December 2026)

The menu Macro: what is typed and done in the text is recorded, played back as one step for Undo in each file, and saved with a name and a key. The saved macros stand in the menu. While recording, the status bar says so in red, and a click there stops. The last recording stays after the program is closed. The shortcuts file holds the macros, and an import only ever adds them. Searches are not recorded yet, and a macro runs once at a time.

## 0.2.107 (16 December 2026)

Searches are part of a macro, with their own text and choices; the Find window keeps its own. Run a Macro Multiple Times plays a macro a number of times or until the end of the file, as one step for Undo in each file. While a macro is played, keys and clicks do nothing, and Esc stops it. The macros in a shortcuts file of the reference program are imported with their keys and submenus, and the message names each step that Chrono Text can't do.

## 0.2.108 (16 December 2026)

Macro › Edit Macros... opens a window with the saved macros: the name, the keys and the steps of each, in plain words. A typed text can be changed, a step moved or deleted, and a whole macro deleted; nothing counts before Apply or OK. The tick boxes in all file windows stand between the list of files and the name. The codes in the color buttons are in Noto Sans Mono.

## 0.2.109 (16 December 2026)

Edit Macros is a window with sections, as Keyboard Shortcuts is, with a search field. The last recording stands first in it and can be changed too. The texts of searches and replacements in a macro can be changed. While a macro runs longer than a second, the status bar says so. Restore Defaults in Keyboard Shortcuts works on all pages at once. The ready-made shortcuts of another editor leave F1 with Help › About. Deleting a step in Edit Macros no longer reads a step that is gone.

## 0.2.110 (16 December 2026)

The list in Edit Macros is wide and shows the key of each macro, with the buttons × and +. The page has only the name, the steps and their buttons, with Delete Macro beside the name. A macro has one key: a new one takes the place of the old one, and a macro with more keys keeps the first. The search finds keys too. A sentence about a wrong name or expression stands between the steps and the buttons, where nothing moves for it.

## 0.2.111 (17 December 2026)

A key in use can always be re-assigned: also when the first of two keys is in use, and when one key starts other shortcuts. One wide question with a warning triangle names every action that loses its key, with its menu. Save Macro says "Key:".

## 0.2.112 (17 December 2026)

The underlined letters on buttons, boxes and labels show only while Alt is held, in the window in use. The letters work all the time. The menu bar and the menus stay as they were.

## 0.2.113 (17 December 2026)

The question about a key in use is as wide as its text. In the window that asks for a key, what is in the way is bold, orange or red, and a command is named with its menu.

## 0.2.114 (17 December 2026)

The Theme Editor has a line height for the whole text, from 100 to 200%. The up and down keys and the mouse wheel go through the list of sizes one by one. Fonts that are installed while the program runs work at the next opening of the Theme Editor or Settings. Cascadia Code and Cascadia Mono ship with the program.

## 0.2.115 (17 December 2026)

Settings › Text area › Theme has a group for the font of the text area: Font family, Font size, Line height and "Allow themes to override these settings". With the box ticked a theme's own font wins; without it every theme uses the font, size and line height of Settings, and the Theme Editor shows those three gray.

## 0.2.122 (17 December 2026)

Text area scaling has the same slider as User-interface scaling: the slider of Settings › General became the shared class CScaleSlider, with ticks above and the value at the right edge; Text area scaling adds a tick at every stop and a larger one at 0. The slider of 0.2.121 is gone.

## 0.2.121 (17 December 2026)

Text area scaling: the zoom is one level for every tab and both text areas, a number of points from −9 to +9 added to the size of every part of the text (decision 204). Settings › Text area › Theme has the group "Text area scaling" under the font group: a slider with a tick mark at every stop, a larger one at 0, and the value at its right, as "+2 points". View › Zoom › Zoom In, Zoom Out and Restore Default Zoom, their keys and Ctrl with the mouse wheel move the same level and keep it at once; it comes back at the next start and goes with Export and Import. Synchronize Across Views is gone from View › Zoom: with one level there is nothing left to synchronize. Importing the reference program's main settings file is left for a later version that imports it as a whole.

## 0.2.120 (17 December 2026)

Keys of the number pad work: Qt on X11 never runs a shortcut of the number pad itself, it only matches the key of the main row, so Chrono Text runs them itself. Ctrl+Num+, Ctrl+Num-, Ctrl+Num/ and Ctrl+Num1 to Ctrl+Num9 reach their own commands, never those of the main row, and the other way round. Such a key has one name wherever it is shown, as Ctrl+Num+ in place of Qt's Ctrl+Num++; the settings file keeps Qt's way of writing.

## 0.2.119 (17 December 2026)

The lists of fonts in Settings and the Theme Editor are a fixed 180 px wide when closed and 300 px when open. The lists of sizes hold 5 to 16, 18, 20, 22, 24, 28, 36 and 48; other sizes can still be typed. Save Macro fills in the first free key of Ctrl+M, 1 to Ctrl+M, 9, and Search › Mark... has Ctrl+M, Ctrl+M as its default. ROADMAP steps 26 and 27 moved to right after step 22.

## 0.2.118 (17 December 2026)

The lists of fonts also leave out the fonts for Chinese, Japanese and Korean of a listed font (Noto Sans CJK JP, Noto Sans Mono CJK JP, Noto Serif CJK JP) and its Display fonts (Noto Sans Display, Noto Serif Display). On the development computer the list went from 47 entries to 42.

## 0.2.117 (17 December 2026)

The lists of fonts in Settings and the Theme Editor leave out a font whose name is another font of the list with the name of a writing system behind it, such as IBM Plex Sans Thai or Noto Serif Bengali; on the development computer the list went from 58 entries to 47. Localization moved in the sidebar of Settings to between Search and Languages.

## 0.2.116 (17 December 2026)

Cascadia Mono is the first font of the text area, and a font a theme names that isn't on the computer shows in the font of Settings. Source Code Pro and Roboto Mono ship with the program. The lists of fonts in Settings and the Theme Editor have one entry for each font, leave out fonts without Latin letters and fonts of signs, and have the tick box "Only monospaced". The line height goes in steps of 5%. The font group, the boxes of the status bar, the number of recent files and the own extensions of a language work at once, and Cancel takes them back.

## 0.2.123 (17 December 2026)

New default themes Chrono Light and Chrono Dark; the old ones are Classic Light and Classic Dark.

## 0.2.124 (17 December 2026)

The requirements describe the new default themes.

## 0.2.125 (17 December 2026)

The system tray and the sounds.

## 0.3.126 (18 December 2026)

More than one instance.

## 0.3.127 (18 December 2026)

Tabs between instances: Move to New Instance, Open in New Instance, and a tab dragged to another window or out of every window.

## 0.3.128 (18 December 2026)

Settings > Window > Multi-instance page (More than one instance, System tray), Sounds on Settings > Search; unsaved and new tabs move to another instance through a copy of their text.

## 0.3.129 (18 December 2026)

The language list of Settings > Editing > Indentation fills its group and is at least 150 px wide; the page scrolls only when the values beside it don't fit.

## 0.3.130 (18 December 2026)

Find in Files in the tray menu, with lines below Activate and above Close Tray Icon; test_bookmarks expects Chrono Light's change colour.

## 0.3.131 (18 December 2026)

The Settings window starts at 760 x 600 and goes no smaller; Keyboard Shortcuts keeps its size; test_settings_general follows the Multi-instance page.

## 0.3.132 (18 December 2026)

Keyboard Shortcuts opens at 760 x 600, the Theme Editor at 840 x 790, both no smaller than 760 x 600; a shorter All languages sample; Tab goes by the part of a field that shows.

## 1.0.133 (18 December 2026)

Chrono Text builds the shared windows, the look and scaling, pop-up placement, localization and restart from the Chrono C++ library.

## 1.0.134 (18 December 2026)

The Chrono C++ library through FetchContent: one clone of Chrono Text is enough to build it.

## 1.0.135 (18 December 2026)

The update from the Chrono C++ library 1.1.0: Check for updates in Settings > General, Check for Update in About, the update window, and Restart through Exit with the backup.

## 1.0.136 (18 December 2026)

Version bump to test the update.

## 1.0.137 (18 December 2026)

The update reaches GitHub (TLS plugins, ca-certificates and OpenSSL in the package); the window first opens at 1000 x 800; text area scaling starts at +1.

## 1.0.138 (18 December 2026)

The library 1.1.1; version bump to test the update.

## 1.0.139 (18 December 2026)

Localization is called Regional Formats; the library 2.0.2.

## 1.0.140 (18 December 2026)

The section numbers of test_settings_of_languages; Regional Formats in a CMake comment.

## 1.0.141 (18 December 2026)

Chrono Dark: the line number, bookmark, change history and fold margins are 1E1E1E.

## 1.0.142 (18 December 2026)

A margin without a background of its own has that of the margin in Chrono Dark or Chrono Light.

## 1.0.143 (18 December 2026)

Export takes the themes for light and dark mode; the library 2.0.3.

## 1.0.144 (18 December 2026)

The grey button of the own toolbar color shows the color that is chosen.

## 1.0.145 (18 December 2026)

Library 2.1.4: the short date can have a format of the user's own (Custom).

## 1.0.146 (18 December 2026)

The library 2.2.8: the names of days and months in Regional Formats follow the program's language; the date together at the top, the legend against the right edge, the heading Short date.

## 1.0.147 (18 December 2026)

Font size (Settings) and Size (Theme Editor) are number fields of 4 to 72 points, up raises the size and every change shows at once; the Theme Editor's lowest step is Same as normal text; sizes outside 4 to 72 are used as the nearest; FontSizeList removed.

## 1.0.148 (18 December 2026)

Line height becomes Line spacing, a plain value 0 to 20 of pixels added at the normal zoom and scaled with the zoom; lineSpacing in settings and themes, lineHeight no longer read; Settings greys Font family, Font size and Line spacing where the theme in use sets them while themes may override.

## 1.0.149 (18 December 2026)

The Theme Editor has tick boxes for Font family and Font size; unticked they show normal text's value grey and write an empty value; a ticked color or font starts from what it showed grey; MS-DOS Style keeps Lucida Console and 10 points each until it has its own.

## 1.0.150 (18 December 2026)

The chrono-cpp-library 2.2.10: the rows of the Settings list scale exactly with the window, so it has no scroll bar above 100%.

## 1.0.151 (19 December 2026)

The chrono-cpp-library 2.2.11: one loop draws every tick mark, and list rows divide the room their window states, so the Settings list has no scroll bar at any scale.

## 1.1.152 (20 December 2026)

The desktop offers Chrono Text in Open With for every text file type and every language's extensions, never for a kind that isn't text (decision 273).

## 1.1.153 (23 December 2026)

The program uses the shared library 5.0.72 (before: 2.2.11), and its windows have the colours of the library's new built-in themes. The parts it draws itself take their colours from the library's table: the document tabs, the toolbar's lines, the status bar, the document list, and the completion list and parameter box where the theme of the text gives none. How the program works did not change, except that the file windows of Import and Export in Settings remember their place and size.

## 1.2.154 (23 December 2026)

The base of the layered editor themes, not used by the program yet: nothing on the screen changed. New are the table of every part of every language with its standard colour, the root themes for dark and light, the layers, the program's own theme files in JSON, changed copies that hold only their changes, and the conversion of theme files of the reference program. The 25 shipped themes are there in the new form. A test compares all their colours with the old files: every part that a theme names looks the same, except the parts of Chrono Dark that had the colour of another part (in Pascal, TCL, Gui4Cli, Python, VHDL and YAML, and two marks). Parts that a theme left out have their standard colour now, and Dart, F#, Markdown and Zig follow the standard colours, as does JSON5, which no theme colours today. The old theme files moved to the tests.

## 1.2.155 (23 December 2026)

The program uses the layered editor themes. A theme holds only the colors that it gives itself; every other color comes from the layer above: the 19 standard colors that all languages share, normal text, and Chrono Text's own standard colors. The Theme Editor has the standard colors in All languages, a tick box for every color, also of normal text, and says on the page of a language where a color comes from. Themes are JSON files that say light or dark, and the lists for light and dark mode show only their own kind. XML themes in the user's folder are converted at the first start and stay as they are. New (+) makes a theme with every box off, for dark or for light mode, or a copy of the theme in the window. Import takes both kinds, and Export writes a theme for Chrono Text or for other programs. The shipped themes look as before: 89,722 colors of languages and 3,150 of the text area were compared, and none differs except the corrected parts of Chrono Dark and parts that a theme never named. Two old faults in tests were repaired: one looked for the background where the edge of a bracket is drawn, the other expected a sample to grow that already showed all its lines. The sample of All languages now also has room for the box below its last line. In a text of the language Escape Sequence (ANSI) every line without a color code can be read: such lines disappeared when the next line with a code started with it.

## 1.2.156 (23 December 2026)

The windows have three kinds now, on two classes of the Chrono C++ library 5.1.80. Dialog boxes (the messages, the questions, Summary) are its CDialogBox. The windows with fields (Rename, Go to..., Find in these search results, Save Macro, Change Text, the name of a theme, Import, Export, a custom text) are its CDialogWindow, which blocks: they can be resized, always open in the middle of the main window, and their messages go on over more lines. The windows that stay beside the text (Settings, Keyboard Shortcuts, Theme Editor, Edit Macros, About, Find, Find Characters in Range, the Column Editor, Run a Macro Multiple Times) are the same class without blocking. The minimize button went; the last three can be resized and remember their size and place. No window is modal for Qt any more: the library's own blocking takes its place, also for the file, print and color windows, so the main window can still be moved, minimized and maximized, and answers a drop. A tab dropped on a window that can't take it, for whatever reason, now stays where it was; before, a new window started, or the tab could disappear. The two windows tell each other the result over a connection of their own.

Every window that saves a file asks "... already exists. Do you want to replace it?" with a dialog box of the program; only Qt's print window still asks that itself. While a dialog is open, the main window doesn't look whether files changed on disk; it does when the dialog closes. Exit in the tray menu works while a dialog is open.

In the window Import only the list of the parts scrolls now, and only when it is higher than 360 at 100%. The sentence above it and what can't be imported below it are always whole, and the window becomes higher with them, also while it is made narrower (FittingList). With more than 4 files that can't be imported it names the first 4 and "and 12 more", so it fits on the screen when a whole folder was chosen. A long word in a note wraps too. Enter closes Summary also after a click in its text. Find closes when its search is ready, also while a dialog is open.

A tab dragged to another window on Wayland stayed in the first one too, always: the window that takes it went by the action that Qt proposes, which is a copy between two programs there. It goes by the Ctrl key now; found with two running windows and a real mouse on closed test screens, on X11 and on Wayland. The dragged data has new names, so a window of an older version that is still open after an update leaves the tab alone, and it opens in a new window.

An update has a box for each step, with an icon and a width of its own. In the dark theme the list of sections in Settings and the windows like it is darker. The tests that compare a theme file leave out the version of the program that wrote it, and the test of the tab colors follows the theme in use.

## 1.2.157 (23 December 2026)

Documents only. ARCHITECTURE.md named the shared parts by the folders they had before the Chrono C++ library; now by those of the library. ROADMAP.md: the update check is done, and so are parts 1, 2, 4 and 5 of the UI theme. REQUIREMENTS.md and STATUS.md tell about the update check.

## 1.2.158 (23 December 2026)

On Settings › Text area › Theme the group with the font, its size and the line spacing has the title "Text area font" (decision 596).

## 1.2.159 (23 December 2026)

No dialog box and no window on top has a minimize button under KDE on X11 any more, as long as the main window is on the screen: 1.2.156 only asked for it, and KDE ignored that. The windows that Qt opens from its own print window still have it. A dialog box is at least 420 pixels wide
and shows its whole title, such as "Installing update". Both come from the Chrono C++ library 6.0.82. The class names say what each window is: Settings is a `CPreferencesWindow`,
the Theme Editor is `ThemeEditorWindow`. New test: `test_title_bars`, under a real KWin.

## 1.2.160 (23 December 2026)

Files whose names and places say what they are; nothing on the screen changed. The sources of the editor themes stand in `src/editor_themes/` instead of among those of the documents, `theme_file` is `theme_export`
there. `file_manager` is `files_on_disk/desktop_programs`; in `src/settings_pages/` the files that add a section are `*_section`, and `colors_page` is `theme_choice_page`. The two root themes are
`editor-theme-dark.json` and `editor-theme-light.json`, their parts `data/editor-theme-parts.json`. What only tests read stands in `tests/data/`. Two old icons are gone from `art/`. The Chrono C++ library is
7.0.83, which also leaves the minimize button out of the windows that Qt opens from its own print window.

## 1.2.161 (23 December 2026)

No colour of the interface is written in the code any more. The colours that only Chrono Text has stand in two UI theme files of its own, for dark and light; the seven colours of the toolbar look as before. The
messages of the Find window have the theme's colours for success, an error and information, and what a search in Settings finds is marked in the theme's colour for a warning. The Theme Editor opens at 840 x 790.
A test fails on a colour in the code. The Chrono C++ library is 7.0.84. Every document of the project was read against the code; this log got the entries of 0.2.123 to 1.1.152, which were missing, from their commits.

## 1.2.162 (23 December 2026)

The window with the settings is called Preferences, in its title, its questions and in every text that sends the user there; "Settings" stays for what is set. Edit Macros has only its own name as title.
OK and Cancel have their icons in every window, and between the last field and the buttons is 24 pixels everywhere: a message stands in that room (`CDialogWindow::setMessageLine`) and no longer keeps room of its own.
In the Theme Editor "From ... in All languages" stands to the right of its own color, and 22 samples are 20 lines at most, with the same parts in them, so that no page of a language needs a scroll bar at 840 x 790.
Cancel of the progress of printing has its icon too. The Chrono C++ library is 7.0.86.

## 1.2.163 (23 December 2026)

OK, Cancel, Yes and No have their icons in the questions about documents too, such as the one about saving a file.

## 1.2.164 (23 December 2026)

The 23 shipped editor themes beside Chrono Dark and Chrono Light are written from a list of their basic colours; every one looks as before. No colour of the text stands in the code any more: what a theme leaves
out comes from the root editor theme, the dark or the light one, so letters can always be read on their background. The page "All languages" of the Theme Editor has no scroll bar at 840 x 790 either: its sample is as
high as the room beside the rest, measured with the rows of Normal text, the part with the most of them, so that it keeps its height whichever part is chosen. Six samples that were shortened in 1.2.162 had lost the
sign of a second block to fold or an indent guide, and have it again. The Chrono C++ library is 7.0.87.

## 1.2.165 (23 December 2026)

The sample of "All languages" in the Theme Editor keeps its height too while something has one value for all styles: the sentence that then stands at Normal text is counted. The page is measured only after the
layouts inside it are up to date, so the sample doesn't jump for a moment when another part is chosen.

## 1.2.166 (23 December 2026)

The room for that sentence is always kept free, so the sample keeps its height also when a box of "One value for all styles" is ticked while another part than Normal text is chosen.

## 1.2.167 (24 December 2026)

The long date is set in Preferences › Regional Formats, with one "Follow the system" for the short and the long date (D-003; chrono-cpp-library 7.0.88). Edit › Insert › Date Time (long),
$(LONG_DATE) and %date_long% write it; `text_words::inWords` is gone. Who changed nothing gets the computer's long date there now.

## 1.2.168 (24 December 2026)

Preferences › Regional Formats (chrono-cpp-library 7.0.90): the fields of the short and the long date start at the same place, and the frame around them keeps its height with
or without "Follow the system".

## 1.2.169 (24 December 2026)

Preferences › Regional Formats (chrono-cpp-library 7.0.91): the same small gap stands above "Short date" as above "Long date".

## 1.2.170 (24 December 2026)

Preferences › Regional Formats (chrono-cpp-library 7.0.92): the gaps above "Short date" and "Long date" are 12 at 100%, so the dates are exactly as high as the legend beside them.
The frame has one height with and without "Follow the system", and no empty room is kept below the last example.

## 1.2.171 (24 December 2026)

The section "Languages" of Preferences is called "Programming Languages"; the menu Language and the keys of the settings file keep their names. The list of sections has no margin
after its longest name any more (chrono-cpp-library 7.0.93), so it stays as wide as it was.

## 1.2.172 (24 December 2026)

Chrono Text builds and starts on Windows (step 38, part A), with Microsoft's compiler and Qt 6.10.2. On Linux nothing changes. uchardet comes with the source for Windows,
where no system has it. The settings are a file there as well: Qt's own way would have been the registry. A saved session with paths of Windows was taken for one of the other
system and refused; on Windows it opens. A program for Windows gets 8 MB for its stack, as on Linux, because a regular expression can go deep. All tests pass on both; those about
rights, links, scripts and fonts of Linux are skipped on Windows.

## 1.2.173 (24 December 2026)

The list of sections in Preferences, Keyboard Shortcuts, the Theme Editor and Edit Macros is at least 180 pixels wide at 100% (chrono-cpp-library 7.0.95). No page needs a horizontal scroll bar
because of it, at the first and the smallest size of each window and at 100, 125 and 150 percent; tests check it. The Theme Editor opens at 854 x 790 in place of 840, because
a sentence that wrapped gave 18 of its pages a vertical scroll bar; the other windows keep their sizes.

## 1.2.174 (24 December 2026)

What Chrono Text can do on Linux it does on Windows too (step 38, part B); REQUIREMENTS.md, "On Windows", says what is different there. On Linux nothing changes.
Saving replaces a file with ReplaceFile of Windows, so the attributes and the access rights stay; Qt's own way loses them. After a cancelled print AbortDoc drops the pages. The print window waits for its
answer by itself, as the library asks, and blocks the main window: tried on a real screen, and it opened every time. Not tried, because they need a hand at that computer: dragging a tab to
another window, a drop on the text, the system tray, and whether the window of the first instance really comes to the front.
Nine rounds of review found, among others: a link in a text could start a script on Windows, a save that failed halfway could lose the file, and Save As took names such as "a:b". All repaired. The window for
saving of the library, 7.0.96, now refuses such a name. On Linux one thing changes: a new tab named "1/2" prints with that name in the header, where it was "2" with a folder that it doesn't have.

## 1.3.175 (24 December 2026)

Chrono Text has a setup for Windows (step 38, part C): for everybody or for this user, with the icon from art/chrono-text.svg, "Open with" and "Default apps" for all 256 extensions the languages have, and
Check for Update. Tried on a Windows computer: installed both ways, updated over a running program with text that wasn't saved (it came back), and uninstalled, after which nothing of the setup is left.
Two rounds of review found: the box "Installing update" kept Chrono Text open while its setup waited (repaired in the library, 7.1.97), the About box had no licence there, uninstalling a running Chrono Text
left files behind (it now asks to close it first), and, on Linux too, a second window with unsaved text was not asked about it when the desktop logs out.

## 1.3.176 (24 December 2026)

Chrono Text comes in twelve more languages (step 41): da, de, en_GB, es, fi, fr, it, ja, nb, nl, pt_PT and sv, with the words of the library's own translations. Someone whose computer runs in one of
them starts in it, unless a language was chosen. A program in Japanese needs a font for it, so Noto Sans JP comes along for a computer that has none. A window with sections is as wide as its widest page
needs (chrono-cpp-library 7.1.98), and lists and dropdowns are as wide as their words. The texts of the status bar were never marked for translation; now they are.

## 1.3.177 (24 December 2026)

Chrono Light and Chrono Dark name Cascadia Mono, which comes with the program, in place of Courier New, which Linux doesn't have. The exception that took their font away on Windows is gone. "Font family" in Preferences is grey with
these two themes, as "Font size" already was, until "Allow themes to override these settings" is off. Between two themes that look the same, one of them with a font the computer lacks, Preferences kept showing the fields of the one before; repaired.
The entry in the desktop's menu says "Text Editor" in the twelve languages of the program; the check of the packages looks for all of them.

## 1.3.178 (24 December 2026)

"Edit text and source code", the comment of the entry in the desktop's menu, is in the twelve languages of the program too.

## 1.3.179 (24 December 2026)

Normal text has a tick box at Font family, Font size and Line spacing in the Theme Editor, as every other part has. Unticked, the text takes that value from Preferences, and so do the parts that follow normal text. No theme file is
changed. "One value for all styles" gave the line numbers its own size and font when normal text had none in the theme; they follow normal text now.

## 1.3.180 (24 December 2026)

Every window for files, folders, colors and printing opens at the size and place where it was left, each kind its own, also after a restart (REQUIREMENTS.md, Theme, fonts and UI scaling, 6.8). `kept_window_places` keeps
them in the settings with `chrono::keepPlaceOfDialog()` of the library, 7.1.99. The first time they open in the middle of the main window, a place partly beside the screens becomes the nearest one on them, and one on a screen that is gone the middle of the main window. The window for
the file that is printed to is made by Qt itself, so it is caught when it shows; where the desktop has a file window of its own, as KDE has, that one shows and its place is the desktop's. Tested without a window manager, and with a real KWin on X11 and Wayland. The Print window keeps with its size whether its Options are open: Qt always starts with them closed, in a window
as large as with them open. Import and Export of Keyboard Shortcuts had the place of those in Preferences, and have their own now. A test that resizes a window from inside can be answered by KWin
with the old size, so under KWin the test writes the kept values itself.

## 1.3.181 (24 December 2026)

Smaller tabs. With "Small tabs" off a tab has the size of the small tabs until now, with a smallest width of 140 pixels; the small tab is 28 high and at least 120 wide, with text of 94%. Qt's style keeps 12 pixels between the border
of a tab and what is in it. `TabRoomStyle`, a thin layer between Fusion and the scaled style of the library, makes that 7 for the small document tabs, so that small tabs with long names become narrower too. Above and below it is 2 in place of 6: the letters g, p and y lost their tails in a tab of 28. At the sides at least 6 was asked: at 150% the rounding takes one off.
The small text comes from `exactFont()` of the library: Qt draws whole pixels only, and showed both texts at 13 pixels at 100%.

## 1.3.182 (25 December 2026)

File types on Windows has tick boxes that work. A tick writes the ordinary default of the user (`HKCU\Software\Classes\.ext`); on Windows 10 build 19045 made-up extensions showed that Windows follows it at once, over a
default of all users too, and that the former program is back when ours is gone. A choice the user made in Windows wins, but only one with its Hash: without it Windows takes the ordinary default. An extension without any
default is opened with the first program that offers itself, so after the setup Chrono Text opens many that nobody chose it for; the page doesn't count those as ticked, else "Select unused" would have nothing to do and
a tick couldn't be removed. Asked about an extension, `AssocQueryString` can make an empty key for it under `Explorer\FileExts`. A page that only shows must not write, so the program is worked out from the registry; compared with the
answers of Windows for all 256 extensions the 249 with a name are the same, and the other 7 have no name in Windows and get that of their file.
A newer Windows 11 keeps the choice of the user under `UserChoiceLatest` and lets the old `UserChoice` stand, out of date, so the new one is read first. That comes from what others wrote about it; there was no such computer to try it on.
`test_settings_keys` crashed: since the twelve languages, Page Down in the list of languages there chose Danish for all tests after it. Every test puts English back now.

## 1.3.183 (25 December 2026)

File types for every language. Linux: the packages bring the kinds of file that desktops don't know, so each of the 98 languages has a
tick box that works; .ts belongs to TypeScript while videos stay videos; no more messages about what isn't possible.
Windows: every language keeps its tick box, gray when all its extensions are, and an explanation says why extensions are
gray and how to choose Chrono Text in Windows.

## 1.3.184 (25 December 2026)

PgUp and PgDn in the windows with a sidebar (Preferences, Keyboard Shortcuts, the Theme Editor): a list or a table that has the
keyboard keeps them and scrolls by a page, and at its end nothing happens. They went to another section. With library 7.1.101.

## 1.3.185 (25 December 2026)

Installing changes the program of no file. The desktop entry named 289 kinds of text, and GNOME and desktops like it open a kind with
a program that names it before one that names only its parent: .cpp, .py, .toml and .json went to Chrono Text without a tick. It names
plain text alone now, from which all the others descend, so Chrono Text stays in "Open With" for them and for .svg. Measured on
copies with KDE and gio: where there is a program for plain text, nothing changes; a tick keeps working.

## 1.3.186 (25 December 2026)

The rest of roadmap step 26, with 37.6 and 37.7. Preferences › General has two kinds of high contrast and Custom.
Every text in high contrast has a contrast of 7 to 1, checked by tests over every role and every part. VS Code themes can be imported, the colors of the text and those of the window, and exported.
On the page of a language in the Theme Editor every part of the text area has its own boxes, and MS-DOS Style's font stands in the root themes.
An imported VS Code theme looks as in VS Code: `data/vs-code-colors.json` holds VS Code's own defaults for its four kinds of theme and which of its colors belongs to each of ours. A test compares them
with what VS Code shows for five themes, 1 step of 255 allowed. In high contrast a selected row and an active tab have an outline, because no gray has both 3 to 1 beside black and 7 to 1 behind white text.
There are two kinds of high contrast, light and dark, each with an editor theme and a theme list. Parts such as the current line, the brackets and the marks can have a border, which the text area, the sample and the document map draw and VS Code themes bring along.
The three choices for the current line became one tick box. An imported theme whose name exists is asked about in one window with Overwrite, Rename and Cancel.

## 2.0.187 (25 December 2026)

One import and one export, from the shared library 7.1.103 (D-005). The windows and files of Import and Export, the reading of VS Code themes and the keeping of Custom moved there; Chrono Text tells the library only which parts it has (`ChronoTextParts`).
Imported editor themes of every kind wait for Apply in the Theme Editor now, not only those of VS Code. Files of every older version still come in, also the one that 0.2.96 wrote itself.
Export takes the themes as the Theme Editor shows them, saved or not. Settings imported in the Theme Editor together with a theme choose it when it is saved, because until then it has no file.
Five rounds of review found: a byte order mark that hid a UI theme, a full disk that made every later import fail until a restart, damaged themes that were not named when nothing else was left, and Cancel that did not always do what the requirements say.

## 2.0.188 (26 December 2026)

The tick box "Preview" in the dialog of File › Import... (D-006), with the shared library 7.1.104. `TextStyler::showPreview()` puts a theme over the one in use and the one that is edited, without changing which those are.

## 2.0.189 (26 December 2026)

The tick box "Activate theme after import" in the dialog of File › Import... (D-007), with the shared library 7.1.105. `ChronoTextParts::themeToShow()` picks the editor theme for the preview and for activating it.

## 2.0.190 (26 December 2026)

The window "Installing update" has a full bar with moving stripes, from the shared library 7.1.106 (its D-088).

## 2.0.191 (26 December 2026)

The title bar of the Import window names the file, from the shared library 7.1.107 (its D-089).

## 2.0.192 (26 December 2026)

Preferences and Keyboard Shortcuts are never smaller than 760 x 600 at 100%, the same in every language, with the shared library 7.1.108 (its D-090). A page that needs more room gets a scroll bar: in Finnish only Indentation has one at the bottom. `test_smallest_window` checks in every language that the buttons are whole at 760. The Spanish button "Restaurar valores predeterminados" was one pixel too long and is now "Restaurar predeterminados".

## 2.0.193 (26 December 2026)

Three files with shortcuts come with the program, beside it in `keyboard-shortcuts/`: the default keys of Chrono Text, those of VS Code and those of the reference program (D-008), with the shared library 7.1.109 (its D-091). Import... in Keyboard Shortcuts opens their folder and always shows its window. A theme of the reference program is called by its real name. `test_shortcut_sets` checks that each file comes in completely and that the first one equals the default keys; the package check and `build.bat` check that all three are there.

## 2.0.194 (27 December 2026)

Start or Stop Recording has Ctrl+Shift+R as its default key, in the program and in its two files with shortcuts (D-009). A user's own Ctrl+Shift+R stays with the command that has it. The Import window names the program that a file with shortcuts is of, with the shared library 7.1.110 (its D-092).

## 2.0.195 (27 December 2026)

The files with shortcuts of VS Code and of the reference program have the formats of those programs (D-010), so the Import window names the program they are of. The keys are the same as in 2.0.194: `test_shortcut_sets` compares each import with the former files, now in `tests/data/shortcut-sets/`. The import knows the macro commands of the reference program and the other order of the two keys of Cut, Copy and Paste. A file with the full set of VS Code brings no question first.

## 2.0.196 (27 December 2026)

Export... in the Theme Editor asks first for which program the theme is, in a window of its own (`ThemeTargetDialog`, D-011), and the window for saving then has only that kind. It is called "Export to...", as in the other exports, and the windows for files to import "Import from..." (library 7.1.111). The code that changed the end of the file name along with the kind is gone.

## 2.0.197 (27 December 2026)

User Defined Languages, step 17 (D-012), with the shared library 7.1.112 (its D-094): the editor with its four tabs and Styler, a lexer of our own, the languages in the Language menu and in the Theme Editor, and import and export. The format of the files, the coloring and the folding follow the
description of the reference program. `test_user_languages` compares 40 texts with the styles and levels that it gives, and checks that a change in a text gives the same as coloring the whole text; `test_language_editor` checks the windows, the themes and the import. `language_styles`, built with the tests, prints the
styles and levels of any text for any language file, and compares them with a file of expected ones.

## 2.0.198 (28 December 2026)

Compare, step 18 (D-013): `src/compare`, the submenu View › Compare, two items in the menu of a tab, the section Compare in Preferences, and six looks in the editor themes. Equal lines stand level with empty space that is only on the screen (`line_gaps`, `text_stack`). Git and SVN are read from their files, without running anything; Qt's
SQLite plugin goes into the packages for that. `test_compare` checks the result of comparing, `test_compare_repositories` the reading of repositories, and `test_compare_view` the window: missing lines above line 1, word wrap, folding, editing, saving byte for byte, and the tabs going back. `compare_lines` prints a comparison.
Two older tests were out of date since the smaller tabs of an earlier version and are right again: `test_documents` and `test_desktop_fonts`.

## 2.0.199 (29 December 2026)

Shortcuts with Shift and a sign (D-014): kept as Ctrl+Shift+8, by the key on the keyboard in use, and they run in the menus too. The library names the key; the tables of the US keyboard are gone from the program. Keys kept in the old form are corrected when they are read. `test_shift_and_signs` checks it, on a closed screen with real key presses on a US and a German keyboard.
`test_kept_window_places` asks a window itself for its frame: on X11, on a busy computer, Qt's widget kept an answer from before the frame was there, and the test failed now and then. The program was right.

## 2.0.200 (29 December 2026)

Library 7.1.114: a window opens in exactly the same place, also when the computer was busy (it could come a title bar lower). On a French keyboard, where a digit needs Shift, Ctrl+1 runs its own command in the text and in pairs too, and a kept Ctrl+Shift+1 is not lost. `test_shift_and_signs` presses the French keys, on a closed screen with real ones; it waits until the X server gives the keys to the window, because Qt can call it active before that.

## 2.0.201 (29 December 2026)

After Full Screen, Distraction Free and Post-It the window comes back in exactly the same place, also on a busy computer and when one mode follows another at once. The place was asked of Qt's widget, which on X11 can answer from before the title bar was there; after Post-It the window stood a title bar too low. The program now asks the window itself, and keeps the place it knows while the window is still on its way back. `test_place_after_modes_x11` checks it with a real KWin on a closed screen, with a title bar that is told late.

## 2.0.202 (29 December 2026)

The File menu is shorter: the recent files are always in the submenu Open Recent Files..., directly below Open..., with Restore Recent Closed File, Open All Recent Files and Empty Recent Files List. The tick box "In a submenu" and its setting are gone; the import of a settings file of an older version leaves the value out without a word. The commands keep their names ("File/..."), so every shortcut and every set of shortcuts finds them. `test_settings_of_files` checks the menu.
