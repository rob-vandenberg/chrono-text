# Roadmap of Chrono Text

The order in which Chrono Text is built. The owner decides the order and may change it.

The rows stand in the order of building; a number only names a step.

| Step | What it brings | Status |
|---|---|---|
| 1 | The basic editor: the window, the menus with their first commands, and the complete Preferences window | Done |
| 2 | Opening and saving (encodings, BOM, line endings, the status bar), and programming languages: the Language menu, `langs.xml`, recognising a file's language, and colouring it | Done |
| 3 | Find and Replace: Find, Find Next, Find Previous and Replace | Done |
| 4 | Custom texts: your own texts with a key, with variables | Done |
| 5 | Themes: the editor's colours from theme files, which must look the same as in the reference program | Done |
| 6 | EOL conversion: Windows, Unix and Macintosh line endings | Done |
| 7 | Column editing: selecting and typing in a column with Alt and the mouse (one block with step 8) | Done |
| 8 | The Column Editor: inserting text or sequence numbers in a column (one block with step 7) | Done |
| 9 | The Theme Editor: a window of its own to make and change themes, with a sample and live in the text; own keywords and extensions per language; export and import of the settings | Done |
| 10 | The Search menu: Go to and the other missing commands | Done |
| 11 | Find and Replace in Files | Done |
| 12 | The Edit menu: the missing commands | Done |
| 13 | The View menu: the missing commands, except Text Direction and the Project Panels | Done |
| 14 | The File menu: the missing commands, and Restore Previous Session | Done (0.2.93) |
| 15 | Mark: marking lines that match a search, and the functions on marked lines | Done (0.2.94) |
| 24 | Improvements: lit brackets, Keyboard Shortcuts as a window of its own, export and import of everything, and the Theme Editor with a sample of every part and a tick box for every color | Done (0.2.101) |
| 25 | Shortcuts: a search field that is always ready, two keys in a row, and the shortcuts of VS Code | Done (0.2.104) |
| 16 | Macros: recording, playing back and saving | Done (0.2.108) |
| 20 | The system tray icon and sounds, with their settings | Done |
| 22 | More than one Chrono Text at the same time | Done (0.3.127) |
| 37 | The UI theme: the UI colour table, per-window colours, UI theme files, the UI Editor program and a high-contrast UI theme | Done |
| 38 | A Windows twin of Chrono Text, the testbed for the library's Windows twin (decision 300). | Done: part A, it builds and starts there (1.2.172), part B, everything it can do on Linux (1.2.174), and part C, the setup (1.3.175) |
| 41 | Chrono Text in the 12 other languages of the library: Danish, German, British English, Spanish, French, Italian, Dutch, Norwegian, Portuguese, Finnish, Swedish and Japanese | Done (1.3.176) |
| 39 | The class tree says what each window is (decision 593): CSettingsWindow with what windows of settings share, and on it CPreferencesWindow (Preferences) and CShortcutsWindow; CThemeEditor becomes ThemeEditorWindow. The user notices nothing | Done (1.2.159) |
| 26 | Themes of our own, Chrono Dark and Chrono Light, with standard colors that all languages follow. All color themes that come with the program are made new, from a list of their basic colors. Import of themes of another editor, as it exports them. Each theme file says whether it is light or dark, and the choice of the light or dark theme lists only that kind | Done |
| 27 | Three sets of shortcuts to choose from: those of the reference program, those of VS Code, and a set of our own. They are three files that Import... in Keyboard Shortcuts offers; our own set is the default keys (decision 722) | Done (2.0.193) |
| 28 | Check for updates and install them, as code shared by every Chrono program | Done (1.0.135; a box for each step in 1.2.156) |
| 42 | One import and one export, the same in every Chrono program, with all parts in one file (decisions 705 to 711) | Done (2.0.187); with a preview of the themes (2.0.188) and the choice to activate them (2.0.189) |
| 40 | Messages in the space above the buttons of a window, where a window has one | Done (1.2.162) |
| 17 | User Defined Languages: an editor for languages of your own, with colors per theme, in files that the reference program reads and writes too | Done (2.0.197) |
| 18 | Compare: comparing two files, a standard function of the editor; also with the disk, the clipboard, Git and SVN | Done (2.0.198) |
| 19 | Plugins: a way for other developers to add functions | Not started |
| 21 | Markdown support: colors in the text, and a formatted preview beside it | Not started |
| 23 | Improve YAML support, like Home Assistant | Not started |

## Step 37 in detail: the UI theme and the UI Editor

The UI theme is the table that defines the colours of the user interface (decision 274): 27 base colours and 109 roles in library 7.0.84. It
is a sub-project of its own, completely separate from the editor theme of step 26; the two meet only at the end, in
import and export, where both can be merged into one file (decision 277). It lives in the shared library, in
the library's own project folder, so every Chrono program gets it; the full plan, with the table proposal and the
colours found in the code, is the plan `UI-COLOURS-AND-UI-EDITOR.md` there. Each part below gets its
own changelist, "Proceed" and release, so the owner can stop after any part.

The rules (the owner):
1. Every colour of the user interface comes from the table, every single one; none is written into the code
   (decisions 253, 271).
2. One entry per role, never one per place, never one per value. Roles may share a value. A new role only where no
   role has that meaning, and only with the owner's yes.
3. The table is organised logically, by kind of user-interface element, and every shade (hover, pressed,
   highlighted) is marked as a shade of an existing colour.
4. One dark and one light UI theme at first (decision 278). More shades of grey are in the freezer (decision 107).
   Only light and dark as such; a high-contrast theme is the one purposeful addition (decision 212).

The parts:

37.1. **Done.** **The owner judges the plan** in `UI-COLOURS-AND-UI-EDITOR.md`, the proposed new table (16 base colours, about
      63 roles in 18 groups) included.
37.2. **Done (library 3.0.12).** **The new table in the library:** groups, roles, marked shades, base colours. A theme or the user changes a base
      colour (every role on it follows) or one role alone. Per-window colours: each window's style has its own table,
      no global colour lookup, so a window can keep a theme of its own (Q371).
37.3. **Done (library 7.0.84, Chrono Text 1.2.161).** **The colours written into the code go to the table**, in the library and in Chrono Text: the Settings search
      marks, the key dialog's orange and red, the About box frame copy (P51), the toolbar icon tints, the search
      results colours, the Theme Editor sample marker and the colour button border (decision 271).
37.4. **Done in the library.** **UI theme files with Load and Save.** Each file says which program and version saved it and whether it is dark
      or light (decision 272). It has a section name of its own, so it can later share a file with an editor theme
      (decision 274). The built-in dark and light UI themes become two such files. Open: a "Created" date and time
      (Q370).
37.5. **Done (library 3.1.13).** **The UI Theme Editor program**, built in the library right after the new table (37.2), before 37.3 and 37.4
      (the owner, 20 December 2026, decisions 280, 281). Started by one script; three windows open at the same time:
      a. a sample main window, modelled on Chrono IP Scanner's: title bar, menus with tick marks, separators and a
         right-click menu, tooltips, a toolbar with text, icon and toggle buttons, a field with placeholder text, a
         dropdown (also disabled), a search field, tabs with small icon buttons beside them, a tree with a sortable
         header, the expand/collapse-all toggle, group rows, a selected row and grey text, scroll bars, the preview
         panel (below), a status bar with text, the progress bar and the resize grip, and buttons that open a warning,
         question, information and error message box;
      b. a sample Preferences window on top, with as many sections as needed to show every other element: groups,
         buttons, the "New" button with its dropdown arrow, OK, Apply (also disabled) and Cancel with their icons, the
         menu button, fields, number fields, dropdowns, sliders with the large tick mark, radio buttons, tick boxes,
         keyboard shortcut buttons with the key dialog's orange and red, colour buttons, a tree with tick boxes and
         bold group rows, the Settings search with its marks, the preview panel, and disabled controls;
      c. the preview panel, in both windows, expanded and collapsed: the full-height splitter bar (a colour of its own,
         today the window background) with its grip, the handle bar that expands and collapses it, and inside a title,
         a grey subtitle, labels with values, headings, grey explanation text, links and a small table with a header;
      d. the colour editor: the colour groups on the left, their colours on the right, each a base colour or a lighter
         or darker shade of one; a switch between the dark and the light UI theme; every change shows at once in the
         other two windows, hover included; it keeps its own readable colours whatever is being edited;
      e. Load and Save of UI theme files (program name and version, dark or light, the colours, under a section name
         of their own); the built-in dark and light themes become such files (this brings 37.4 forward).
      Every element uses an existing colour where the meaning is the same; new colours (the splitter bar, the group
      row background, and any the samples need) are listed in the report for the owner to strike. Many changes are
      expected once the owner sees it working.
37.6. **A high-contrast UI theme**, for monitors of the visually impaired (decision 212); two of them, light and dark (decision 697). Done in 1.3.186.
37.7. **The meeting point with step 26, last:** import and export of UI themes, alone or merged with an editor theme
      into one file, told apart by their section names (decisions 274, 277). Export asks the format: JSON for VS
      Code, XML for the reference program (decisions 275, 276). Done in 1.3.186.

## Step 26 in detail: the layered editor themes

The editor theme is the theme files that describe every colour of the text area (decision 274). This step is the
editor theme only; the UI theme is step 37 (decision 277). The full description is
the description of the layers, a private document. Each part below gets its own changelist, "Proceed" and release, so
the owner can stop after any part. The first part raises y in the version: 1.2.x (decision 236).

State (1.3.186): done, all parts. 26.4 was done in 1.3.179 and 26.6 in 1.2.155; 26.3, the font of MS-DOS Style, VS Code's format
of 26.8 and 26.9 came with 1.3.186.

26.1. **The root layer.** A built-in theme inside the program, not a file, with a dark set and a light set, chosen by
      the brightness of the theme's background; without any theme file the program is still usable (decision 151.2,
      Q192; points 1, 2, 14, 15). A colour whose box is off takes that of the layer above; a background that is off in
      every layer is transparent (decision 150). The text area gets a named colour table, filled from two root themes
      (dark and light) that the owner builds in the Theme Editor and that ship in the program; the colours now written
      into the code move there (decision 254), MS-DOS Style's "Lucida Console" and 10 points included (decision 265).
26.2. **Standard colours for all languages.** In All languages: Comments, Keywords, Numbers, Text in quotes and so on,
      each with text and background and a tick box. Every part of each of the 93 languages belongs to one standard
      colour; a test checks that every part is in the table. A language starts with every box off and follows the
      standard colours. Every shipped theme looks exactly as before, except the corrected parts of Chrono Dark (decision 519) and the parts
      that a theme never named. An own or imported XML theme looks as before too; a part that it doesn't name gets its
      standard colour, where it had that of normal text (decision 151, Q191; points 3 to 8).
26.3. **Every part per language.** Margins, selection, caret, line numbers, marks and so on each get a tick box on a
      language's page, off at first; ticked, that colour counts for this language only. "For all languages" goes
      (decision 156; point 16).
26.4. **Font, font size and line spacing in the root layer**, controlled from Preferences > Text area > Theme; a theme may
      set its own, as a colour does with its tick box (decisions 190, 191; point 24). To settle on this part's
      changelist: what Ctrl++ and Ctrl+- change.
26.5. **Each theme file says light or dark, and which program and version saved it.** The choice of the light theme
      lists only light themes, that of the dark theme only dark ones (decisions 208, 272; point 25). The files are the program's own, in
      JSON.
26.6. **The conversion finds the standard colours** of the user's own and imported themes, without a button: it moves colours that most
      languages share into the standard colours and switches off the boxes that are the same; nothing looks different
      afterwards (decision 151.3; points 9, 11).
26.7. **Chrono Dark, Chrono Light and every shipped theme made new the cleanroom way**, as layered themes: the reading
      chat writes each theme's basic colours, the coding chat makes the theme from that list alone; the names stay
      (decisions 140, 168; points 20 to 23).
26.8. **Import and export in both formats** (decisions 165, 151.4 to 151.7, 275, 276; points 12, 13, 17 to 19):
      a. import reads the reference program's XML and VS Code's JSON color themes;
      b. export asks the format: JSON writes a theme VS Code can use, XML a theme the reference program can use;
      c. to settle on this part's changelist: the tick box "Write every color of every language", and how colours per
         language map onto VS Code's layout.
26.9. **The meeting point with step 37, last:** an editor theme and a UI theme merged into one file at export and
      split again at import, told apart by their section names (decisions 274, 277). Waits until step 37 has its own
      import and export.
