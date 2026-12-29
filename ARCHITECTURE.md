# Architecture of Chrono Text

C++20, Qt 6 Widgets, built with CMake.

1. `src/main.cpp` starts the application; `src/application_arguments.*` gives Qt its arguments, with `-nograb`;
   `src/application_setup.*` sets the names, the settings' place (group `appearance`) and the language at start.
2. `src/main_window.*` is the window: the menu bar and the text area, and what each working menu item does.
3. `src/menu_table.h` holds the format of a menu definition: one line per item, with its level, text, shortcut and
   command. `src/menu_builder.*` turns a definition into a Qt menu, greyed out where an item has no command.
4. `src/menus/` holds one file per menu. Every text is marked with
   `QT_TRANSLATE_NOOP("Menu", ...)` and translated where it is shown.
5. `third_party/scintilla` and `third_party/lexilla` hold the unchanged library sources (`third_party/SOURCES.md`);
   `cmake/scintilla.cmake` builds Scintilla's own Qt widget and `cmake/lexilla.cmake` builds Lexilla.
6. `tests/` holds the Qt Test programs.
7. `art/chrono-text.svg` is the application icon's one source: CMake builds it into the program for the window, and
   the packages install it for the desktop.
8. `packaging/` makes the Linux packages, run by `build.sh`: `builder/` makes a Ubuntu 22.04 builder image with its
   own Qt and builds the program folder in it (the program, Qt's libraries and plugins, `qt.conf`, the licences);
   `nfpm.yaml` turns that folder, the desktop entry, the app description and the icon into a `.deb` and an `.rpm`;
   `extend/package-check.sh` checks an installed package. The CMake switch `CHRONO_TEXT_BUILD_TESTS=OFF` leaves the
   tests out of that build.
9. Languages: `src/language_switch.*` puts a language in use and sets every registered text again on a language
   change (`showTranslated`). `cmake/translations.cmake` gives the target `update_translations`, which gathers the
   texts into `translations/chrono-text.pot`, and builds every `translations/chrono-text_<code>.po` into the program
   under `:/i18n`, with the library's own texts and those of Qt; `translations/qt/` holds the words of Qt that differ from the program's
   (`words_<code>.ts`) and the catalogs that Qt does not have. `tests/test_translations.cpp` checks that no text is missing. A text that a
   function of the program translates must be marked with `QT_TRANSLATE_NOOP`, or it never reaches those files.
10. Theme and scaling come from the Chrono C++ library, `src/chrono/look/` there (`src/chrono_library.h` makes its names part of
    `chrono_text`): the colour table and its built-in UI themes, `theme_painter.*` (the parts Fusion would shade itself), the UI scaling and
    the icons of the shared windows. `useLibraryLook()` in `src/application_setup.cpp` puts it in use, Noto Sans included. `src/settings/appearance.*`
    keeps the theme, scale and language in the settings group `appearance`. Chrono Text's own icons are in `art/icons-dark/` and
    `art/icons-light/`, and the fonts for the text area in `fonts/`; both are built into the program.
11. Dialog boxes are the CDialogBox of the Chrono C++ library, every other window beside the main window its CDialogWindow: with
    `setBlocking(true)` a window with fields, without it a normal window on top, with `keepPlace()`. No window is modal for Qt: the library's
    `CWindowBlocker` blocks. So `QApplication::activeModalWidget()` is `CWindowBlocker::current()`, a dialog of Qt's own is asked with
    `CWindowBlocker::ask(&dialog)` in place of `exec()`, and the program closes a window that can be blocked with `CWindowBlocker::close()`.
12. `look/window_place.*` of the library keeps a window's size (at 100%), place and maximized state in the settings;
    `src/single_instance.*` finds the copy that runs already, through a local connection, and `src/instance_start.*` decides how a start goes on.
13. The About box is the CAboutBox of the library; `src/license_file.*` finds the LICENSE it shows.
    `LICENSE` is the shared licence file of the Chrono programs, unchanged: one line per paragraph, for the About box;
    `src/menus/help_menu.cpp` is the menu Help; the settings keep its keys under its first name, "?" (`MenuDefinition::savedName`).
14. `src/scale_keys.*` gives the main window the keys of the UI scaling, and stores the scale in `appearance/scale`.
15. Documents (`src/documents/`): `document.*` is one open file or new file with its own text area;
    `document_tabs.*` holds them in a tab row (`document_tab_bar.*`, which marks the current tab) above a stack of
    their text areas; `file_commands.*` does the File menu's New, Open, saves and closes with their questions;
    `file_dialogs.*` the open and save dialogs (`save_dialog.*` with "Append extension", `file_types.*` the types per language); `document_file.*` reads and writes whole files (QSaveFile, so a
    failed write leaves the old file whole where the folder allows); `questions.*` shows a question through
    CDialogBox. The questions and the file dialogs are functions the tests replace, so the tests answer without
    windows.
16. `src/documents/recent_files.*` keeps the recent files list in the settings (`recent-files/list`);
    `recent_files_menu.*` shows it in the submenu "Open Recent Files..." of the File menu. A document remembers its file's time and size on
    disk (`Document::rememberDiskState`), and `FileCommands::checkCurrentOnDisk` compares them. `single_instance.*`
    (changed from the copy in 0.0.12) hands a later start's files to the running one, percent-encoded, one line
    each, before its "show" line; `filesAsked` in `application_setup.*` picks them from the arguments.
17. `src/documents/session_store.*` keeps the open tabs between starts in `~/.local/share/chrono-text/backup/`:
    `session.json` lists the tabs (path or new number, pin, selection, part in view, current tab, and for unsaved tabs the known disk
    state and the backup file), and one backup file per unsaved tab holds its text. It writes every 7 seconds when
    something changed and at Exit, and removes backups no tab uses. The main window gets the folder from `main.cpp`;
    without one (the tests that do not test it), Exit asks instead.
18. Encodings: `src/documents/encodings.*` names the encodings as the status bar shows them and converts between a
    file's bytes and the program's UTF-8 text, through Qt for UTF-16 and `character_conversion.*` for the character sets:
    the system's iconv, and on Windows tables made from it and the code pages of Windows, so both give the same text
    (OEM 720, which iconv lacks, has its own table); `encoding_detection.*` finds a file's encoding, with the system
    library uchardet (pkg-config; the packages depend on it; `cmake/uchardet.cmake` builds `third_party/uchardet/` on Windows); `encoding_commands.*` and `encoding_menu.*` give the
    Encoding menu its commands and radio mark. The menu builder keeps each item's untranslated text as its data, so
    such parts find their items.
19. `src/documents/document_status_bar.*` fills the main window's status bar from the current tab: it follows the
    text area's update and modification notices, and watches the Insert key for the typing mode.
    Its texts stand in `src/documents/status_bar_sections.*`, one widget whose routine `place()` chooses the forms of the
    texts, measures them, divides the room that is left and places the sections. What gives way first is the table
    `givingUp` there.
20. Languages: `src/documents/languages.*` holds the table of languages (menu text, key, status bar name), reads the
    extensions from `langs.xml` (`data/langs.xml`, built into the program as a resource) and recognises a file's
    language; `language_menu.*` gives the Language menu its radio mark and choices. Each document keeps its language
    and whether the user chose it; the session stores both.
21. Themes: `src/editor_themes/text_theme.*` holds a whole theme, the styles of its languages and its global styles, and finds a theme by name, the user's own file first. Its files are those of item 215;
    it also reads the XML files of the reference program, for the conversion.
    `tests/test_text_theme.cpp` also checks, when the build is configured with a patterns file
    (`CHRONO_TEXT_NAME_PATTERNS`), that the shipped data files hold none of those names outside the root element.
22. Colouring: `src/documents/lexer_setup.*` says per language which Lexilla lexer, keyword lists, sub-styles and
    properties it gets; `text_styler.*` applies a theme to a text area in the order of description 03 section 3, and
    its `TextStyler` keeps every tab coloured (on `DocumentTabs::documentAdded` and on a changed language).
23. The named global colours are applied by `text_styler.cpp` as Scintilla element colours. `TextStyler::showDark`
    switches between the light-mode and the dark-mode theme; `main.cpp` calls it when `Appearance` says the theme
    changed.
24. The theme's extra extensions: `TextStyler` hands the theme in use's `<LexerType ext>` lists to
    `languages::setOwnExtensions`, and `languages::recognise` checks them before `langs.xml`.
25. EOL conversion: `src/documents/line_ending_menu.*` connects Edit › EOL Conversion's three items, converts with
    Scintilla's `SCI_CONVERTEOLS` (one undo step) and then `Document::setLineEnding`, and greys out the current tab's
    line ending. The session store keeps each tab's line ending.
26. Column editing: `src/documents/column_editing.*` sets every text area's Scintilla options for columns, virtual
    space and several carets, and filters its keys so a column becomes carets before a moving key, Enter or
    Backspace, and Escape leaves one caret. Edit › Paste and Delete go through it for one line per caret and for
    line endings at every caret; `replaceEachSelection` puts a text into each selection (also for the Column
    Editor).
27. `src/documents/begin_end_select.*` keeps each tab's start for Begin/End Select and its column form, and the check
    marks and greying of the two items; `src/documents/column_mode_tip.*` shows the Column Mode Tip.
28. The Column Editor: `src/documents/column_numbers.*` holds the number rules (reading a field in its format, the
    balloon text, the sequence with repeat, width and padding); `src/documents/column_editor.*` is the dialog, made
    by MainWindow on first use, which inserts through `column_editing::replaceEachSelection` or line by line, and
    keeps its values in the program's settings under "ColumnEditor".
29. The shared Preferences window, `src/chrono/sections_window/` of the library: `c_sections_window.*` (the ancestor: list, pages,
    button places, size and place), `c_settings_section.*` (a page: groups, save, revert, restore defaults, the
    signal changed), `c_settings_buttons.*` (OK, Apply and Cancel, also for the Theme Editor) and `c_settings_window.*` (their rules). Nothing in it names Chrono Text or
    includes one of its headers: `c_window_look.*` holds what a program hands in (scaling, frame colour, icons, window
    place), set by `useLibraryLook()`. It needs the dialog box of the library, `dialog/c_dialog_box.*`.
30. `pages/c_general_section.*` there is the General section; a program implements `CGeneralProgram`. Chrono Text does
    in `src/preferences.*`, which also opens the window. `program_restart/c_program_restart.*` of the library deletes files
    and starts the program again; `main()` calls it last, after its windows and settings are gone.
    `c_scale_slider.*` there is the slider of a scale with its value at its right edge (`CScaleSlider`, `CArrowSlider`),
    used by User-interface scaling and by Text area scaling.
31. `pages/c_keyboard_shortcuts_section.*` there is the list of commands and keys, `pages/c_key_question.*` its
    questions; a program implements `CShortcutProgram`, and gives its actions a `subSection` to divide them over
    sub-sections (`CKeyboardShortcutsSection::addTo()`), or none for one list. Chrono Text does in `src/keyboard_commands.*`: it collects the
    menu items marked with `markWorking()`, the UI scaling keys and the commands of `src/text_area_keys.*`. That file
    gives every text area the keys in use; keys Scintilla's own table cannot hold run through an event filter.
32. `src/settings_pages/theme_choice_page.*` is Chrono Text's own section of the Preferences window; `TextStyler` keeps the themes for
    light and dark mode.
33. The library's `src/chrono/regional_formats/c_regional_formats.*` holds how dates, numbers and the like are written, reads the computer's
    settings and keeps the user's; `sections_window/pages/c_regional_formats_section.*` is its page. It needs no other shared class.
34. `sections_window/c_search_field.*` of the library is the search field of a window with sections, switched on with
    `CSectionsWindow::enableSearch()`; the window keeps the list to the sections that match. `c_page_search.*` finds the
    words on a page and marks them; a page keeps a control out of it with `CPageSearch::leaveOut()`. A program that
    copies the Preferences window also needs the icon `search.svg` for light and dark.
35. `sections_window/c_section_keys.*` of the library holds the keys to the search field and to the previous and next
    section: an event filter of the whole program, because a key goes to the field with the focus first. The program
    hands in others with `CSectionsWindow::setKeys()`; Chrono Text does in `src/preferences.cpp`. The order of Tab is made
    from the places on the screen, in `CSectionsWindow::focusNextPrevChild()`.
36. `src/menu_bar_keys.*` decides when Alt and F10 go to the menu bar and when the menus' letters are underlined; Qt's
    menu bar moves the focus. It answers two hints of the style with `setStyleHintAnswer()` (`look/scaled_style.*` of the library),
    which also takes the colours of the tabs (`setTabColour()`). A program that sets neither sees no change.
37. `src/documents/text_look.*` holds how the text area looks apart from its theme (`TextLook`), reads and keeps it in the
    settings, and gives it to a text area. `TextStyler` applies it to every tab after the theme, so a new theme keeps it.
    `src/documents/line_numbers.*` keeps the line number margin of one text area as wide as it needs.
38. `src/settings_pages/` holds Chrono Text's own pages of the Preferences window. `SettingsPage` makes the rows (tick box,
    round buttons, number, list, text field), translates them, greys what does not work yet (`comesLater()`) and gives
    the search the other names of a page. Each page changes its own part of `TextLook` and keeps what was saved of it.
    `addAppearancePages()` adds them to the window.
39. `src/documents/editing_rules.*` holds the rules of Preferences › Editing (`TypingRules`, `Indentation`), and reads and keeps
    them. `TextEditing` (`src/documents/text_editing.*`) gives them to every tab, and the indentation of its language when
    that changes. `MouseRules` (`src/documents/mouse_rules.*`) does what Scintilla cannot be told: a Ctrl+click without a caret
    more, and a right click that keeps the selection. `src/documents/whole_line.*` copies, cuts and pastes a whole line; a
    mark next to the text on the clipboard says that it is one. The pages are `typing_page.*`, `indentation_page.*` and
    `completion_page.*` in `src/settings_pages/`, added by `addEditingPages()`.
40. The main window holds the `CRegionalFormats` in use: from the settings at the start, from the Regional Formats page at every
    change, and from the computer when its formats change. `DocumentStatusBar` writes its numbers with it.
41. `src/search/` finds. `Finder` holds the options, runs the commands and tells the results; `FindWindow` only shows the
    choices and asks. `text_search` does the searching in a text area, with Scintilla's own search. `MatchCounter` counts in
    pieces of a few milliseconds between the other events. `MatchBackground` gives the matches in view a background, with
    Scintilla's indicator 28, and searches no more than the part on the screen. `HistoryField` is a field with its last
    texts, `ResultLine` the bottom line of the window. `SearchOptions` and `FindSettings` are kept in the settings under `search/`; the page
    is `src/settings_pages/search_page.*`.
42. `StatusBarSections` places the fields of the status bar, leaves out those switched off, and tells which one was clicked.
    `StatusBarMenu` (`src/documents/status_bar_menu.*`) holds the tick boxes and keeps them in the settings under
    `status-bar/`. `DocumentStatusBar` opens the menus of the menu bar itself, which the main window gives it, for a click.
43. `src/documents/text_place.*` takes and puts back the place in a text: the selection and the part in view. A text area has
    its real size only when it is painted for the first time, so `TextPlaceRestorer` sets the part in view just before that
    painting. Until then `textPlace` gives the place that waits, so a tab that was never shown keeps it at Exit.
44. `popup_placement/c_popup_placement.*` of the library opens every menu and dropdown list inside its window. One event filter on the
    application, installed by `useLibraryLook()`, moves a `QMenu` or the list of a `QComboBox` at its Show event: Qt has chosen
    the place and size then, and nothing is on the screen yet. No menu or list does anything for it itself. On Wayland the
    compositor gets the moved place relative to the window, so the same code works there and on X11.
45. Replacing: `src/search/text_replace.*` replaces in one text area, as one step for Undo; it finds the next match before it changes the
    present one, moves the selections along, and checks the new size before the first change. `finder_replace.cpp` is the
    part of `Finder` behind the three buttons, with their messages. A tab that was not painted yet since the start gets its moved
    place through `setWaitingTextPlace`. The status bar counts the length once before each painting, not at every change.
46. Regular expressions: `src/search/regular_expression.*` is the only file that sees Boost.Regex (`third_party/boost-regex`, headers only,
    in standalone mode). `searched_characters.h` gives it the UTF-8 bytes of the text area as characters, without a copy, and holds the
    clock that stops a search; `unicode_traits.h` answers its questions about characters with Qt's tables, so that ICU isn't needed. The
    clock is asked at every 65,536th step through the text; the library's own limit of steps is raised and only the net under it, because
    it also stopped ordinary searches in large files. A stopped search throws `text_search::TakesTooLong`, which `Finder` turns into
    a message. `text_replace::replaceAllMatches` collects every match with its new text first and changes the text only then.
    `MatchCounter` counts in a thread of its own, in a copy of the text, because a search of the library can't be interrupted and continued.
47. Custom texts stand in `src/custom_texts/`. `CustomTexts` holds the list in use, each text with a hidden id and its `QAction`, and keeps it in the
    settings array `custom-texts`. `text_words` fills in the words in one pass. `CustomTextInserter` puts a text in with
    `column_editing::replaceEachSelection`, keeps the items of Edit › Insert in step and opens `CustomTextList`. `CustomTextDialog` is the
    window. `KeyboardCommands` makes every text a command with the id `Custom text/<id>`, so that keys work for it as for all.
    The shared `CKeyboardShortcutsSection` knows nothing of texts: a program that gives `CShortcutProgram::ownSubSection()` a name has a last sub-section
    whose actions the user makes himself, and which is shown without actions too.
48. `CSectionsWindow` is a window of the type dialog with the buttons of a plain window. Only a dialog gets a parent from Qt on X11 (WM_TRANSIENT_FOR),
    which keeps it above the main window; on Wayland both types have one.
49. `WindowPlace` gives a window its place once, before it is on the screen, with `QWindow::setFramePosition()`. The window exists at that moment, and
    `move()` would place its content there, because Qt does not know the size of the title bar yet. Only its size is fitted again later.
50. Preferences › Window: `TabSettings` holds how `DocumentTabs` and its `DocumentTabBar` look and what closes a tab. `FileCommands` signals
    `leaveAsked()` when a closing command left no tab, and the main window closes as by Exit. `StatusBarMenu` holds the six boxes for the menu and
    for `ToolbarAndMenusPage`; `DocumentStatusBar` hides the bar and shows it again while it has a message.
51. Preferences › Files: `FileSettings` holds every value, `FileCommands` the ones in use; it signals `settingsChanged()`, and the main window hands
    them to `SessionStore`, `RecentFiles` and `RecentFilesMenu`. `FilesPage` is the base of the pages: each shows and reads its own part of the struct.
52. Unsaved text: `SessionStore::storeNow()` runs on its timer and at the start of leaving, whatever the settings. Only after `closeForExit()` answered for every
    tab does `storeAnswered()` or `forget()` remove the copies. `restore()` brings back every tab with a copy, also when files are not reopened.
53. Log out on X11: Qt gives `commitDataRequest()`, in which the main window asks, and then sends `QEvent::Quit`, which closes the windows; the
    answer is remembered only for that. Elsewhere the desktop closes the window, or the copies bring the texts back.
54. Preferences › Programming Languages: `LanguageSettings`, held by the main window. `LanguageMenu::setLook()` takes the language actions out of the menu and puts back
    those that show, in the order the menu was made with. An action that does not show is an action of the main window, because a shortcut
    works only while its action belongs to a widget. `letScroll()` (`look/scaled_style.h` of the library) makes a menu scroll.
55. `ReloadPlace` (`text_place.h`) holds the caret, the selection and the view by line while a file is read again, and puts them back with a
    `TextPlaceRestorer`.
56. `SaveDialog`: Qt changes the extension of the name when a type is chosen, and adds the default suffix in `selectedFiles()`, which its own question before
    overwriting uses. The dialog only says when: the suffix is set in `accept()`. Qt separates patterns with a blank; `setFileTypes()` writes the ";" into the
    list afterwards. `FileSettings::appendsExtension` is kept at once by `FileCommands::keepOne()`, as Always Yes of Save All.
57. `ControlCharacters` types Ctrl with a letter itself when the setting allows it, only for a key that no action of the window has.
58. Searching backward with an expression (`text_search::lastMatch()`) walks over the matches from the top, with the clock of every search, because an expression
    can't be matched from its end.
59. `LanguageList` is the list with tick boxes of Languages and File types. `setGray()` makes a row gray that can still be chosen: Qt's own disabled rows can't. `CSettingsSection::letGroupGrow()` gives one group of a page the height that is left.
60. The Theme Editor (66): `ThemeChanges` holds the themes the user changes, and gives them to `TextStyler::showChanged()`, which uses them in place of the
    file until `forgetChanges()`. `theme_files::save()` writes a changed copy of a shipped theme with its changes only, and a theme of the user's own whole, with `QSaveFile`.
61. `all_styles::applied()` puts the values of "Global override" in a theme before it is used: `TextStyler::theme()` is that result, the pages use the theme as written.
62. `applyThemeStyles()` gives a tab only colors and fonts; the lexer is set again only when the words of the theme differ. Tabs whose language looks the same are skipped.
63. `CSettingsSection::save()` can fail: `hasChanges()` then stays true, and `CSettingsWindow` stays open. `restoreDefaultsText()` is a page's own question.
64. `RowSelection` in `c_sections_window.cpp`: the list of sections selects a row after it made it the current one, so a header is replaced by its first
    sub-section in the selection model itself, for the mouse, the keys and letters alike.
65. `TextStyler::showEdited()` shows the theme that is edited in every tab, whichever is in use, until it gets nothing. `themeInUse()` stays what the settings say.
66. `src/theme_editor/`: `ThemeEditorWindow` is the window (a `CSectionsWindow`), `EditedTheme` the theme with its changes and the one way to change it, `ThemePage` the page of a
    language, made when it is opened for the first time, and `ThemeSample` the text on which the user clicks. The sample handles the mouse and the keys itself and draws its
    frames over the text; the selected words are an extra selection, so that the caret can stand elsewhere. `style_names` gives the plain names; the tables stand in `style_names.cpp` and `style_names_*.cpp`.
67. `data/samples/<language>.txt` are the samples. `⟦` and `⟧` stand around the selected words, `‸` at the caret; they are taken out when the text is read.
68. `CSectionsWindow::abovePage()` is a row right of the search field, and `pageColumn()` takes what stays above the page. `enableSearch()` can get a function that says what
    is found besides the names of the sections; the Theme Editor hands in `ThemePage::find()`, which needs no page. `TextStyler::renameTheme()` tells who used a theme its new name.
69. `theme_folder` (`src/editor_themes/`) knows the names of new themes, reads files from elsewhere (size, XML, styles) and writes theme files. `TextStyler::readThemesAgain()`
    follows every file that came or went, and tells the pages with `themesChanged()`. The numbers of styles and the sizes in a theme are limited where they are
    used, in `applyStyle()`, so that a theme from elsewhere can't make the text area ask for endless memory.
70. `ThemeFileDialogs` holds the two file windows of the Theme Editor; the tests put their own in their place.
71. `SettingsPage::setShown()` hides a row that can never be used; `setUsable()` greys one that another setting switches off.
72. On X11 the text area draws a selection that another window took over in the "secondary" colors; `applyNamedColours()` and `applySelectionColor()` set those too.
73. `own_words` (`src/documents/`) holds the user's own extensions and keywords that the program uses; they are kept in `LanguageSettings`. `languages::recognise()` asks it before the
    theme, and `TextStyler` adds its words to those of a list. Extensions stand in the order in which they were added: the last one of the same name wins.
74. `LanguageFields` shows the lists of words as kinds: a kind is a style of the theme with the lists that color it. Lists that color nothing aren't shown.
75. `CSettingsSection::putSideBySide()` puts two groups of a page next to each other; they take the height that is left.
76. `styledWith()` gives the languages whose styles color one text: HTML, PHP, ASP, JSP and the JavaScript inside them belong together, with the keywords of each in their own list of the
    lexer. The order of the sub-styles in `lexerSetup()` gives them the numbers the themes have. A sample knows the parts of the other languages, but they can't be chosen there.
77. The lists of Forth and VHDL are handed over in small letters, as their lexers compare; the lexers of escape sequences and of error lists are told to color the text after a sequence. `escape_sequence_lexer` holds the lexer of Lexilla for escape sequences, which gives a line without any no style: it gives those lines the style of normal text and hands over only the lines with sequences.
    The DOS style has no lexer: its one style colors the text itself.
78. `data/more_langs.xml` has the languages that the shipped `langs.xml` doesn't have (Markdown, Dart, Zig, F#), in the same format; they come behind those of `langs.xml`, the user's own one included.
79. `derived_styles` gives every theme that is read the styles of those languages, from a table that names for each part a part of another language. Since the themes have layers this counts for XML themes that are converted,
    and for the fonts of these languages; their colours are the standard ones.
80. What Export and Import need of the settings stands in `CSettingsWindow`, which Preferences (`CPreferencesWindow`) and Keyboard Shortcuts (`CShortcutsWindow`) share. `CSettingsPart` is what saves, puts back, writes and loads as one: every page (`CSettingsSection`) is one, and
    `addPart()` adds data without a page. `write()` gives the values in use to other settings, `load()` puts those of other settings in use; pages do it with the functions that read and
    keep the settings file. The values pass through `CPassingSettings`, a settings file that exists for a moment. After an import everything is written once more:
    what differs from the file was skipped, so no page has to count.
81. `CSettingsFile` reads and writes the text of the files: JSON with Application, Backup and the parts by their names. A window has `fileParts()` and a reader (`setFileReader()`) for its own file; without one it reads what it writes.
82. `ThemesPart` (`src/settings_pages/`) holds the themes of a file of an older version until the window saves; `TextStyler::showChanged()` shows them meanwhile, and `TextStyler::themeNames()` also names those
    without a file. `KeptPart` is the same for settings that only a window remembers. Parts load before the pages and are put back after them, because the page Theme chooses from the themes.
83. `PendingChangesDot` (`src/documents/`) is the widget at the left of a tab with unsaved changes: the bar paints its color over the tabs that are not current, and a widget stays above it.
    `DocumentTabBar::placeTabs()` measures every tab again after its dot or buttons changed. The first click of a double click brings the buttons of a tab under the mouse;
    `DocumentTabBar::isSecondClick()` tells `DocumentTabs` that the second one belongs to the tab.
84. `CSectionsWindow::leastWidth()` is what the two rows of buttons need with the room between them; no smallest size goes below it, not for a small screen either. Preferences and Keyboard Shortcuts call `fixSmallestSize()`: their smallest size is the 760 x 600 the program gives, and nothing is measured; `test_smallest_window` checks that their buttons fit in every language.
85. `ThemeSample::parts()` gives the parts that a sample shows, in the order of their first places; `ThemePage` fills its dropdown with them and then with the others. The items hold the place of
    their part in `m_listed`, which stays in the order of the theme file. `CSettingsSection::replaceGroupHeading()` puts the dropdown in the place of a heading.
86. `IncrementalSearch` searches, `IncrementalBar` shows; the bar stands in the column of the main window, above or below `DocumentTabs`. It takes the keys of Find Next and Find Previous through
    `ShortcutOverride`. Its background has an indicator of its own, so that it and Find don't clear each other's. The number of a match is counted in two turns: up to the match, then the rest.
87. `brackets` lets Scintilla color the whole text before it looks for a partner: in text without colors every bracket would count. `findCharacter()` reads the text with the iterator of the
    regular expressions, so that a character of several bytes is one.
88. Bookmarks are marker 20 of Scintilla; `bookmarks` holds everything about them, and `SessionStore` keeps their lines. Scintilla gives the bookmark of a line that goes to the line above, so
    the commands that remove lines clear the bookmarks first.
89. `changed_lines` uses the change history of Scintilla, which can only begin when there is nothing to undo: `Document` begins it when a text is read. Its markers are always on, because the
    commands find the lines by them; `MarginMarks` makes them invisible when the margin is off, or they would color the whole line.
90. `src/highlights/` holds what lights up by itself; `TextHighlights` is the one the window and Preferences use. `SameWord` gives a search to a `MatchBackground` of its own; `MatchingTags` and
    `TextLinks` are each a `ViewHighlight`, which follows the current tab and calls them 100 ms after the last change. Finding is apart from showing: `tag_finder` and `link_finder` know
    only bytes.
91. `tag_finder` reads from the start of the text and not from the colors of the lexer, because those are made only for the part in view. It stops after 50 ms.
92. `src/panels/dock_panel` is the one way to dock: a panel names its key, its sides and its first size, and sets its widget. It has a title bar of its own, because a loose panel gets the
    frame of the desktop otherwise, without a button to put it back. Size and looseness are kept when it is hidden, not with `saveState()`, which would open panels again at a start.
93. `src/search_results/`: `FindAll` takes a copy of one text after the other and searches it in a thread; `TextInMemory` searches with the library's own document class, so that its matches
    are those of Find. The thread makes the lines of the list with their styles; `ResultList` only puts them in. `FoundFile` follows its tab from the moment of the copy, and
    `MovingPlaces` moves all places behind a change at once.
94. The list is a read-only text area with the styles of the theme part `searchResult`, which has no lexer: `applyThemeStyles` sets its styles, the program gives them to the text.
95. `FindInFiles` (`src/search_results/`) runs one thread: `walkFiles()` finds the files, `readTextFile()` reads each, `findIn()` searches it. The thread touches no tab: the texts of unsaved tabs are copied
    before it starts, and everything goes to the list at once, when it ends. The window reads its progress ten times a second, so a file never waits for the window.
96. `FindWindow` moves its options one or two rows down on the tab Find in Files; the fields of all tabs stay in the same places.
97. `FilesRun` is the walk through a folder in a thread; `FindInFiles` and `ReplaceInFiles` give it their job. `replaceInText()` makes the new bytes of a file piece by piece, and proves with the old texts that the
    same pieces give the old bytes; else the file isn't written. `replaceWholeFile()` writes a new file beside the old one, compares the old one once more with what was read, by its bytes and its `FileIdentity`,
    and only then puts the new one in its place. It never writes into the old file.
98. `ReplaceInFiles` leaves files that are open to the Finder, which replaces in the tabs as Replace All in All Opened Documents does.
99. `src/edit_commands/`: `runEditCommand()` runs a command of the Edit menu. `LineBlock` reads the lines a command works on, and puts others in their place: it finds what differs, and sets the selection and the view.
    More than 10,000 separate changes go in as one, because the text area needs time for each.
100. `LineMarks` keeps the bookmarks with their lines when lines change places. It puts two numbers in the history of Undo, around the change; the text area gives them back at Undo and Redo.
101. `file_attributes::take()` gives the new file of a save the owner, group, permissions, access rules and other attributes of the old one, before the text is written.
102. `DocumentCommands` runs the commands of the Edit menu that need more than the text: the language, the path, the clipboard, the settings or the desktop. `Desktop` (`src/files_on_disk/desktop_programs.h`) is the way to the browser and
    the file manager; the tests put their own in its place. The file manager is asked over D-Bus (Qt's DBus library).
103. `changeSelected()` puts another text in the place of each selection, line by line; Convert Case and Redact Selection use it.
104. `Document::setReadOnly()` makes the text area itself read-only, so no key and no command can pass it. Only `setTextFromFile()` goes around it: that is the file, and no change of the user.
105. A file without write permission is no read-only text: `Document::mayChange()` looks at the text area only.
106. `MultiSelect` (`src/search/`) puts all places in the text area in one go (`SCI_SETSELECTIONSERIALIZED`); one by one takes time with the square of their number. The last selection of the text area is the latest one.
107. `AutoIndent`, one for each text area, acts on the signal that only typing gives (`charAdded`). It opens an undo step at the press of Enter and closes it when the text area has handled the key. Comments and strings are known from the
    tags of the styles.
108. `MouseRules` handles Ctrl + double click; `betweenCharacters()` finds the pair.
109. `DockPanel` is the base of every panel: it remembers its size at 100%, its side and whether it is loose, joins the open panels at its side as a tab, and keeps its menu item ticked. The main window allows only tabs at a side
    (`ForceTabbedDocks`).
110. `ClipboardHistory` listens to the clipboard from the start and holds the texts in memory; `ClipboardPanel` shows them. `listedCharacters()` gives the 256 rows of `CharacterPanel`.
111. `AutoCompletion` (`src/completion/`) serves every tab with one `CompletionList` and one `ParameterBox`. Both are children of the window, not windows of their own: they can't stick out of it or take the keyboard. Its key filter is the last one added to a text area,
    so it runs first. A typed character only starts a timer of 0 ms, so fast typing is drawn first; a key that needs the list brings it up to date before it is used.
112. `knownWords()` reads the definition file of a language once: the user's own, that of `data/autoCompletion/` (the reference program's data, unchanged, compiled into the program), or else the keywords of `langs.xml`. `wordsOfText()` finds the words of the text;
    `SuggestionMaker` keeps them while typing narrows the list. `callAt()` looks back from the caret for the function around it.
113. `PairCloser`, one for each text area, closes signs and tags. It knows which closing sign came by itself, so only that one is typed over or removed.
114. `src/view/` holds how the text is shown. `ViewCommands` runs the commands of the View menu and keeps their ticks. `ShownSymbols` and `SymbolsLook` are parts of `TextLook`, so every tab gets them through `applyTextLook()` after the theme and the language.
115. `folding` has the fold commands; `lexer_setup.cpp` says which languages can fold, and `FoldMargin` shows their signs. `HiddenLines` keeps the blocks of hidden lines by two markers, and hides them again after the text area unfolded something by itself.
116. `TextPlace` holds the first line in view as a line of the text, not of the screen, and the folded parts: so the session and a file that is read again bring both back.
117. `WindowModes` has Full Screen, Post-It, Distraction Free and Always on Top. The menu bar gets no height instead of being hidden, because the keys of a hidden menu bar don't work. `WindowPlace::pause()` keeps the place of before a mode, so nothing of a mode reaches the settings. The place to go back to is asked of the window (`QWindow`), never of the widget, whose answer on X11 can be from before the title bar was there.
118. `FileViewCommands` has the browsers (`Browsers`, which tests replace), Summary and Monitoring. `FileMonitor` is a child of its `Document` and looks at the file four times a second: that works on every disk, also one in the network. It reads at most 2 MB at a time.
119. `DocumentTabBar` is Qt's own tab bar, for one row. It stays the keeper of the tabs, their order and their look in every form. Several rows and the column are drawn by `TabBoard` (`src/tabs/`), which takes everything from the tab bar; the tab bar is hidden then.
    The board draws the dot and the buttons itself: `QWidget::render()` on a part of a hidden widget makes Qt lay out that widget's window as if it showed, again at every paint.
120. `TabCommands` runs View › Tab and gives the tabs the colors of the theme (`tab_look`). `openTabMenu()` makes the menu of a tab from the actions of the main menus. `TabSwitcher` (Ctrl+Tab) and `TabPreview` are children of the window that take no keyboard.
121. `DocumentTabs` owns the documents and has two `TabArea`s in an `AreaSplitter`; the second one is hidden while it has no tabs. A `TabArea` is one row of tabs with the texts below it. What changes the tabs of both goes through `DocumentTabs::change()`, which tells the new current tab once, at the end. The first area is never empty: when it loses its last tab, the two swap.
122. A clone is a second `ScintillaEditBase` of the same `Document`, with the same Scintilla document (`SCI_SETDOCPOINTER`). Text, Undo, styles, markers and indicators are shared; looks, margins, caret, scrolling, folding and zoom are not. `Document::textArea()` is the one in use, `textAreas()` has both. `documentAdded` comes again for a clone, with the new text area in use, so that every listener sets it up. Who follows a text area keeps it itself and listens to `currentChanged`, which also comes when only the text area is another one; `otherChanged` is for the area that isn't in use.
123. Indicators are in the shared text, so both text areas would show them. Each gives them a look only where they belong: hidden from the start, given a look by whoever marks, hidden again when left. What shows in both areas at the same time (links, the same word) has an indicator for each.
124. `HiddenLines` are markers of the text, and hidden in each text area by itself: a change of the markers tells the other one (`takeMarks()`).
125. `AreaCommands` runs the commands for two areas and scrolls and zooms them together. It keeps how far they are apart, and knows a movement it caused by the place it left there.
126. `session.json` has every document once in `tabs`. With a second area it also has `second` (its tabs in order, with the place of a clone), `inUse` and `otherCurrent`; an older program ignores them.
127. `DocumentList` makes its rows again, once the program has nothing else to do, whenever the tabs change, and only while it shows. A row knows its document and its area; `tabOf()` gives null for one that has closed since. What the menu of a tab does with several chosen tabs is in `ChosenTabs`; `openTabMenu()` takes it as `SeveralTabs`.
128. `DocumentMap` is no second text area: that would draw and color at every key. `MapPicture` reads the text and the styles of the text area and draws them into an image, at most once in a tenth of a second while typing. `MapPlace` has the arithmetic: which rows of the screen the map shows, where the box is, and what dragging means. One picture takes 0.2 to 2.5 ms.
129. Every letter of the map is drawn large once and made small (`glyphOf`), so it keeps its own shade. Where a wrapped line breaks is counted in columns; the number of rows is that of the text area.
130. `MapPreview` is a text area that has the document only while it shows, so it costs nothing otherwise.
131. `FolderReader` reads folders on threads of its own pool, which is never destroyed: a network that doesn't answer may not keep the program from ending. Its answers come through a shared `Link` that knows whether the reader still lives.
132. `FolderTree` doesn't use `QFileSystemModel` (one root, and it watches every file) nor `QFileSystemWatcher` (a limited number, and silent over a network). It compares a `FolderStamp` of every unfolded folder in view every two seconds, one job per root, so one drive that doesn't answer doesn't stop the others. A stamp of less than two seconds after a change is like no other, because disks can have coarse times.
133. `FolderTree::showEntries()` keeps the rows that stay; that is why both lists have the same order. `m_unfolded` is what is unfolded, also of a root that is gone; `m_folders` has only the rows that exist.
134. In every `DockPanel` the Delete key belongs to the panel, never to the Edit menu.
135. `FunctionDefinition` reads a definition file. Its expressions stand in XML attributes over many lines with comments behind #, and every XML reader turns those line breaks into blanks: `withLineBreaks()` writes them as `&#10;` first. Without it nearly nothing is found.
136. `FunctionFinder` has the expressions compiled and is never changed, so it works on any thread. The end of the piece it searches is the end of the text for an expression, and a match always holds something: the definition files count on both. It looks at the time before every match, because an expression itself only does so when one match takes long.
137. `FunctionSearch` runs one search at a time; a new one makes the one before it unwanted. What was typed during a search is repeated on its result (`m_since`).
138. `FunctionModel` is a model of its own, not a `QTreeWidget`: a text can have hundreds of thousands of functions. Typing changes one number in it (`m_movedBy`), that counts from `m_movedFrom` on.
139. A drawing of the toolbar (`art/toolbar/<style>/<name>.svg`) has one path on each line. `#010101` is the color of the body, `#020202` that of the part, and `#030303` is a gap: `toolbarDrawing()` takes away what lies under it, so the drawing fits on every background.
140. `ToolbarButton` follows a `QAction` instead of showing it (`setDefaultAction`): an icon of the action would also show in the menu.
141. `TextCommandKeys` stops the key of a command, not the command: the action gets a `QEvent::Shortcut` only from the keyboard. So it holds for every key the user chooses. A new command that changes the text belongs in `changesText()`.
142. `MenuBarView` hides the menu bar by taking its height away: Qt doesn't answer the keys of a menu bar that is really hidden. It gives the height back before a menu opens (`giveRoom()`), because a `QMenuBar` that changes its size forgets which menu was chosen.
143. The panels open again after the first `paintEvent` of the main window, so that they never hold up the text. Whether a panel was open is written in `closeEvent`, not when it opens or closes: the modes of the window hide panels too.
144. `renameFile()` never replaces a file: `renameat2()` with `RENAME_NOREPLACE` lets the disk refuse. A disk that doesn't know that gets an empty file made with `O_EXCL` first, which takes the name. Never check first and rename after it.
145. `DesktopOpener` hands files to the desktop, for the File menu and Folder as Workspace. Its `Desktop` is what a test puts its own functions in, so no test opens a window or fills the owner's trash.
146. `TextCommandKeys` asks what stands for the text (the tabs, the window itself and its menu bar), not what is a panel: a new field anywhere in the main window is covered by itself.
147. `SessionFile` is a session file in memory, `SessionCommands` puts it in the tabs and takes it from them. The numbers of the character sets are in `code_pages`.
148. `SessionStore` copies the list of the last time, with its texts, to the folder `previous` beside it before the start changes anything; a list without files or texts isn't copied. Restore Previous Session reads only that copy. `m_came` knows which tab came from which place in the list, so that nothing comes twice while it is open, and comes again after it was closed.
149. `TextPrinter` doesn't use the printing of the text area (`SCI_FORMATRANGEFULL`): that lays out a whole line again for every page it is on, and makes all fonts again for every page. It reads pieces of at most 16 KB; the last row of a piece that ends in the middle of a line goes to the next piece.
150. `PrintStyles` sets sizes in pixels for the resolution of the printer, because a `QTextLayout` without a `QTextDocument` takes points as those of the screen.
151. When the print system leaves out pages itself (`page-ranges` in its options), all pages are sent: choosing twice would leave out the wrong ones.
152. Every test has `CUPS_SERVER=127.0.0.1:1`, at the end of `CMakeLists.txt`: no test can reach a printer. Set it too when a test is started by hand.
153. `PrintSpool` is what makes Cancel work on a printer: Qt sends the pages at `QPainter::end()`, and `QPrinter::abort()` does nothing (Qt 6.10.2, tried on a print server of our own with a made-up printer). The paint engine is made inactive before the end. Qt then warns that the printer is still being painted on, and keeps one closed-off file open; that is all.
154. `Document::limits()` is decided once, by `large_files::limit()`, when the file is read. `Document::shownLanguage()` is the language for colors and folding; `language()` stays what the file is.
155. Only a document made with `isForLargeText` can hold more than 2 GB: Scintilla decides that when the text is made. It has no bytes for styles, so it can never have colors.
156. `FileDrops` is a filter on the application, installed by the main window: the text area takes every drop with addresses for itself and drops them silently, so it must not see them. The files are opened after the drop has ended.
157. `keepOldVersion()` runs in the thread of Replace in Files too: no texts and no questions in it.
158. `settings_folder::folder()` is the only place that says where the settings and the user's own files are. `begin()` chooses it once, before anything is read; the choice is in the data folder of this computer (`settings-folder.json`). A new choice is copied at the next start, because the program still writes its settings while it ends.
159. A chosen folder holds the file `.chrono-text-settings`. Without it the folder counts as one that can't be reached: the place of a disk that isn't there is often an empty folder. The run then works with a temporary copy of the settings of this computer.
160. `file_associations` changes the user's `mimeapps.list` line by line, and one for a single desktop (`kde-mimeapps.list`) only where that says something about the kind. The program that had a kind stays behind ours in the line; so there is nothing else to remember. The desktop entry names `text/plain` alone in `MimeType`: every kind of text descends from it, so "Open With" offers Chrono Text for all of them and for `.svg`. No other kind may be named there, because GTK desktops open a kind with a program that names it before one that names only its parent (measured with gio; KDE doesn't); `test_desktop_file_types` watches over that. It has `%F`, or the desktop passes no files.
    `packaging/chrono-text-file-types.xml`, written by `packaging/new-file-types.py`, is installed as `/usr/share/mime/packages/chrono-text.xml`: the kinds that desktops don't know. The system's own package takes it in and out of its database at the install and the uninstall. A weight of 10 lets the desktop's own kind win. `.ts` has 90; with several kinds for one extension
    the desktop looks at the contents first, so a video stays a video. They descend from plain text (`.jsp` and `.aspx` from HTML): a kind below another one opens with the program of that one.
161. Marks are indicators of the text library, so they move along by themselves (`src/marks/text_marks.*`). Each color has one that isn't seen, whose value is another number for every piece: two pieces side by side stay two, and the highest number at a place is the last mark there. One more indicator carries the color that shows. It is the only one with a look, set for every text area, so a clone and the map need nothing of their own.
162. `Marker` searches in a copy of the text beside the program and marks in turns of 10 ms. Esc reaches it through a filter on the application that is only there while it works, so that the Find window doesn't close on it.
163. The commands of one row of colors stand one after the other in `Command`: `MarkCommands` counts on it.
164. `test_settings_pages` goes through every page of Preferences, Keyboard Shortcuts and the Theme Editor at its first size, on a screen of 1920 x 1080: no page may be wider, also with a font that is 15% wider and with words that are 40% longer.
165. The light of the brackets belongs to the text area, not to the tab in use (`src/highlights/bracket_light.*`), so both areas show their own. `BracketLights` gives one to each area that shows. It looks again when the text area tells that the caret moved, right before painting.
166. `PartnerSearch` looks for the partner in turns: 5 ms at once, then 10 ms between two keys, and it starts again when the text changes. The text area's own search would hold up the window in a large text. It gives colors on the way, in steps that grow within one long line.
167. `CShortcutsWindow` is a `CSettingsWindow` with the pages of `CKeyboardShortcutsSection` and no section above them. A program chooses: `CKeyboardShortcutsSection::addTo` puts the shortcuts in its Preferences window, or it opens this window. The page that was open last is kept by the id of its first action, which doesn't change with the language.
168. Import and Export are those of the library (`CImportExport`, its docs/import-and-export.md). `ChronoTextParts` (`src/import_export/chrono_text_parts`) is what Chrono Text tells it: `CWindowParts` with the settings, UI theme and shortcuts, plus the editor themes and the files of
    other programs. An import that counts at once is done by the settings window that is open, or by one that is made for a moment and never shown. So there is one way in which settings are written, checked and kept. `older_export` puts what an older version wrote in one list where it is now;
    `theme_object` is an editor theme as a part of the file. A theme file that is no JSON stays as it is until its name is known, because what becomes of it depends on the theme it replaces.
169. The ids of the commands in the settings file say "Settings window/...", whatever the group is called on the screen: renaming them would lose keys.
170. A file of shortcuts names a command as the settings file does (`KeyboardCommands::settingsKey`): by its English place in the menus. Custom texts have no name in it; a text that is here already, or is one of the first three, stays that one.
171. `added_shortcuts` reads the shortcuts file of the reference program, and `command_numbers` gives the commands for its numbers. The keys are given for the whole file together. A command that gets none of its new keys stays as it is and keeps its old ones, which can be in the way of another: so it starts again until nothing changes. That ends, because each time one command less changes.
172. `tests/data/export_of_0.2.96.json` was written by 0.2.96 itself. It stays as it is.
173. `TextTheme::textOf()` and `backgroundOf()` are the one place that says which color a part of the text area has when the theme gives none: that of normal text. Who draws a part asks them, and never leaves a color of the text library in place. `test_text_styler` compares the picture after a change of theme with that of a window that never had the theme before.
174. The pages of Preferences are never wider than their window because of three things: `SettingsPage::wideField()` takes the room in its row, `WrappingChoice` is a tick box or round button that can put its words on more lines, and `FieldLabel` does that for the label of a field. With enough room they look like ordinary ones.
175. `CRegionalFormatsSection::Shown` says which groups a program shows and whether Numbers has the currency. What isn't shown keeps its values in the settings, also when the page saves or restores the defaults.
176. `own_parts` has the parts that only the themes of this program know, with the color each has without a theme: item 173 doesn't count for them. Their names in the theme file never change. `EditedTheme::change()` adds such a part with its first color and takes it out again when it has none left.
177. `SampleMarks` gives every sample of the Theme Editor its bookmark, changed lines, guides and brackets; `SamplePieces` gives that of All languages the rest. Both return `SampleSpot`s, the places with their part, which `ThemeSample` uses for a click, a frame and the dropdown alike. In `data/samples/normal.txt`, `⟪name|words⟫` gives the words the look of a part of the theme, and a name that starts with `@` is for the line. The Auto-Completion list and the parameter box are the real ones, over empty annotation lines, and let the mouse through. A new sample needs a pair of brackets, one bracket alone, an indented line and, where the language can fold, a block beside the one with the caret; `test_theme_sample` checks that.
178. `part_colors` is the one place that knows what a color of the theme is when it is switched off; item 173 is for a color that the theme doesn't name at all. `isOff()` is for who draws: a background that is off must not be drawn, so ask the text area for what is behind it, never `normalBackground()`. `without()` is for who shows the color, as the Theme Editor does. The colors of `MatchBackground::colourIn()` are then invalid, and `text_marks::noColor` stands in a palette.
179. `BracketLook` gives lit brackets their look. Scintilla leaves out the color of the line with the caret behind its two bracket styles, so a bracket without a background gets a mark in that color, below all others. The marks are in the text, which two areas can share, so each area uses a number of its own (6 or 7) and hides the other.
180. `ColorButton` is every button with a color. `ColorChoice` keeps the color of the part and the one that shows without it apart: `color()` is what comes back when the box is ticked again; it goes into the theme only while the box is on.
181. In `CSectionsWindow` the search field has the keyboard and the list never does: its focus policy is `NoFocus`, without a focus proxy, because a proxy would draw the list and its row as if they had the focus. `takeKeyboard()` runs before another page comes: when a field with the focus disappears, Qt goes on as with Tab, which selects the words of the search field. Only a window without `enableSearch()` gives its list the keyboard.
182. `CKeyPairs` does every shortcut of two keys in a row, in the main window (`KeyboardCommands`) and in the settings windows (`CSectionKeys`): not Qt's own, which the text area doesn't know. It is an event filter of the whole application and puts itself in front of all others when a first key comes. `First::Field` asks the field first, as Qt does for a single key; `First::Window` doesn't, as single keys of those windows don't. Before a pair runs, the widget with the keyboard gets a `CKeyPairEvent` and can take it, as the search bar does. A command of the text area is sent as a press of the first key (`text_area_keys::run`), so that whoever watches the keys of the text area sees one; `letThrough()` keeps Qt and `CKeyPairs` from taking that press for a shortcut.
183. In the settings file the two keys stand as "Ctrl+K,Ctrl+T", without a space: a space divides the shortcuts of a command. `CKeyboardShortcutsSection::obstacle()` is the one place that says what is in the way of a key; the window that asks for it, its OK and Restore Defaults follow it.
184. `tests/theme_editor_fixture.*` is the beginning that both tests of the Theme Editor share.
185. `ready_made_shortcuts` has the table of the other editor's keys, and makes the set from the keys in use. `isInUse()` is true when making it again would change nothing. A key of that editor without a counterpart stands in a list of its own, so that it is taken away from whoever has it.
186. `keybindings_file` reads the other editor's file: comments and a comma too many are taken out first, outside strings only, and Qt reads the rest as JSON. `keybinding_keys` reads its spelling of keys. The lines are first put together for each command, and then the keys are given for the whole file together, as in `added_shortcuts`; `imported_shortcuts` has what both share, such as the message.
187. A keyboard gives a key with Shift as the sign on it (Shift+1 is "!"). Only the library knows which key that is (`CKeyboardLayout`, `CKeyPairs::waysToWrite()`), and every key is kept without the sign; `text_area_keys` and the search bar look a press up in all its forms. `KeyboardCommands::takeKeys()` corrects keys that an earlier version kept with the sign, which Qt never ran: they come after every key that worked. A digit that needs Shift on this keyboard gets the name of its key only when no command has that press, and stays as it was otherwise. On Wayland the keyboard is known only when the first window gets it, so the kept keys are read again then, unless they were changed in the meantime.
188. What waits in the Theme Editor after an import is kept by `EditedTheme::showImported()`. The library asks `prepare()` before each file of an import; `CChosenParts::isNext` says that the file before it already brought themes into that window, whose changes were asked about then.
189. `merged_keys` is the one place that brings keys of a file together with those in use, for all three kinds of files: `overwriting()` (the file wins) and `lost()` (which commands lost a key). `imported_shortcuts::note()` makes the message.
190. "Fold margin" has two colors in a theme file, which Scintilla draws dot by dot. Only `ThemePage` makes one of them; the theme file and the text area keep both.
191. `src/macros/` has the macros. A `MacroStep` is a command (by the name that the shortcuts use), typed text, or the places of the carets. `Macros` keeps the saved ones and the last recording, with a `QAction` for each; `MacroCommands` is the menu and brings the parts together.
192. `MacroRecorder` doesn't use Scintilla's own recording, which leaves out the new line and reports what other parts of the program send. It filters the events of every text area, asked before all other filters, and looks up with `text_area_keys::commandOf()` what a key does. The other commands come from `KeyboardCommands::used`. Only what is in `recordable_commands` is written down. A click is compared with the places before it, after the mouse button is released.
193. `MacroPlayer` sends typed text as an input method does, because Scintilla asks the keyboard itself which keys are held. It opens a step for Undo in each document it comes to. When the macro has Undo or Redo in it there is no such step: Scintilla can't undo inside an open one.
194. A saved macro is a command in `KeyboardCommands` with `isHidden`: on no page of Keyboard Shortcuts, but part of every question about a key in use. An import that the user cancels puts the macros back through `setOwnActions()`.
195. A `SearchStep` is one search with a copy of all its options. `Finder` tells of each one with `used()`, and plays one with `play()`: it puts the options of the step in the place of its own and back again, and waits until the search is ready. Between `startRun()` and `endRun()` the same question is asked once.
196. `RunsUntilEnd` decides from the place before and after a run whether another one follows. `PlayGuard` filters the events of the whole program while a macro is played: keys and clicks of the person are dropped, Esc stops. The windows of questions and of the progress of a search stay usable.
197. `added_macros` makes steps out of the numbered actions of the reference program's file. `text_commands` has the commands of the text area that a macro can play but that have no key here. `merged_macros` adds macros to those that are there, for every kind of import.
198. `EditedMacros` holds what the window Edit Macros has changed. It is a `CShortcutProgram` around `KeyboardCommands`, so that the questions about a key know the new names and keys. `KeyboardCommands::changeMacros()` puts it in use. `Preferences` opens the window, because Keyboard Shortcuts must be closed then.
199. `addChoice()` in `src/documents/file_window_choices.*` puts a tick box into Qt's own file window, in a row above the name. Every file window with tick boxes uses it.
200. `EditMacrosWindow` is a `CSectionsWindow`; a `MacroPage` is the page of one macro and knows only that macro. `CSectionsWindow::removeSection()` takes a section away, also during a search.
201. `EditedMacros` works with the id of a macro; the recording is the macro with an empty id. The window doesn't block the main window, so `takeOver()` brings in what changed elsewhere and keeps what was changed in the window.
202. `CSettingsWindow::setRestorer()` names the one section whose Restore Defaults counts for the whole window. Keyboard Shortcuts uses it; without it Restore Defaults works on the open section.
203. `MacroPlayer::takesLong` comes from a timer whose signal arrives where the player lets events through: between steps, or while a search or a question is open.
204. `CSectionsWindow::setRowEnds()` puts a text and buttons at the right of the rows of its list, for a window that asks for it. `CRowEnds` draws the rows and holds the buttons; the list is made again at every change, and the buttons come once after it. `setMessage()` puts a sentence in the gap above the buttons, which has its height without it too.
205. `CShortcutProgram::hasOneKey()` says whether an action has one key at most. Macros do: `KeyboardCommands` keeps the first key wherever keys come in, and `CKeyboardShortcutsSection::addKey()` replaces the one that is there.
206. `CKeyboardShortcutsSection::takeFromOwners()` collects every key in the way of a new one, also of the action itself, and asks once. `CReassignWords` is the part of the box that asks it, because its list scrolls and a name that doesn't fit goes to a line of its own; it is as wide as its longest line. `CShortcutProgram::fullName()` gives the name of an action with its menu.
207. `UnderlinedLetters` follows Alt for the whole program and knows the window where the underlines show. `ScaledStyle` asks it for the hint of Qt that hides them, after `MenuBarKeys`, which answers for the menus. Code that paints a text with a letter itself asks the style for that hint, as `WrappingChoice` does.
208. `LineSpacing` (`src/documents/line_spacing.*`) gives a text area its extra room: the pixels of the line spacing at the normal zoom, scaled by the zoomed size of normal text over its own size (Scintilla adds the zoom in whole points, at least one point), and fits it again at every zoom. `line_spacing::ofText()` is the height without that room, for the margins and signs that are as large as the letters; `ofLine()` is the whole line.
209. `InstalledFonts` (`src/settings/installed_fonts.*`) is the one list of the fonts. `readAgain()` asks the font library of the system (fontconfig, which Qt loads already) whether anything changed, lets it look again, and makes Qt forget its list by taking one of the program's own fonts away; then `changed()` tells the texts and the lists.
210. Cascadia ships as separate files for regular, bold and italic, because Qt gives no bold from a font file with all weights in it when the program loads that file itself.
211. The font of Preferences (`TextFont`, in `documents/text_font`) is laid over the theme after its parts are filled in, in `TextStyler`, so the theme files are never changed and switching the box on again brings their own values back. `text_font::ofTheme()` says which of the three the theme in use sets itself (from `TextStyler::ownTheme()`, the theme before Settings), with the same rules, so Settings greys exactly those.
212. Font size in Preferences and in the Theme Editor are number fields (`QSpinBox`) with the limits of the Printing page's size (`PrintSettings::leastSize` and `mostSize`). In the Theme Editor, Font family and Font size each have a tick box in front (`SettingsPage::tickBefore`): it says whether the part has a value of its own, an empty `fontName` / `fontSize` being none. Unticked, `ThemePage::showFont` shows those of normal text of the theme that is edited (MS-DOS Style its own, from `withFont`), and ticking takes the value shown. A color's box (`ColorChoice`) likewise starts from the color it showed grey.
213. The list of fonts (`FontFamilyList`, `src/settings_pages/font_family_list.*`) is shared by Preferences and the Theme Editor in the same way. `InstalledFonts` makes one entry of each font with the rules of `font_names`, and decides whether a font is monospaced by comparing the width of "i" and "W", because Qt's own answer misses some, as Noto Sans Mono. Whether only those are shown is one value in `InstalledFonts`, so the boxes of both windows follow each other.
214. The colours of the windows are the roles of the shared library's colour table: `coloursOf(widget).colour(ColourRole::...)`. `Appearance::showTheme()` calls `useTheme()`, which gives the style its table, every window its palette, and the menus and dropdown lists theirs. What the program draws itself asks the table at every paint, so a change of theme needs nothing more: the document tabs (`Tab`, `SelectedTab`), the lines of the toolbar, the status bar and the document list (`WindowSeparator`), the focus frame of the Theme Editor's sample (`FocusRing`). The completion list and the parameter box have the editor theme's colours, and without those the library's of a list and of a tooltip (`own_parts`). A list that works while the text has the focus (`CompletionList`, `TabSwitcher`) has the property `chronoShowsFocus`; without it the library draws its chosen row grey.
215. Editor themes with layers: `LayeredTheme` (`editor_themes/layered_theme`) holds only what a theme gives itself. `layered_theme::complete()` makes the flat `TextTheme` of it that the rest of the program uses; text and background each come from the first layer that has them: the language, the standard colour of the part, normal text, each with the root theme (`data/root-themes/`) behind it. `theme_parts` is the table of every part of every language (`data/editor-theme-parts.json`: number, name, list of words, standard colour), `standard_colors` the 19 standard colours, `theme_json` reads and writes the files, `theme_conversion` makes a layered theme of a theme file of the reference program. A changed copy of a shipped theme holds only its changes (`changes()`, `withChanges()`): `null` in the file is a box that the copy switches off. The shipped themes are `data/editor-themes/`: Chrono Dark and Chrono Light, and 23 that are written from a list of their basic colours. `tests/test_layered_themes.cpp` compares every colour of Chrono Dark and Chrono Light with their files of before, and of the others with the file that the program exports, as the text area shows it. No colour of the text stands in the code: what a theme leaves out comes from the root theme (`part_colors::ofRoot()`, and normal text in `TextTheme`), and `tests/test_colors_in_code.cpp` watches over that.
216. The files of the themes: `theme_files` is the one way to read, save, convert and compare them, the user's own or shipped; `theme_export` writes the XML for other programs, every colour resolved. `older_themes::convert()`, called once at the start, converts the XML files in the user's folder and remembers their names in `.converted-themes.json` there; a damaged file is remembered too, one that couldn't be written isn't. The root themes also have colours for parts of no kind that make no sense as normal text (terminals, with bold where a terminal has it, changed lines, search results), and none for "Global override", because off means normal text there.
217. In the Theme Editor `EditedTheme` changes the layered theme and makes the whole one again for the tabs and the sample. `layered_theme::above()` gives the colour that shows while a box is off, and `layered_theme` also says which layer it comes from, for the line on the page of a language. A language has a page when it has a sample in `data/samples/`.
218. A dragged tab carries, beside its data, the name of a local connection (`CDropSender`, `chrono::drop_answer` of the library). The window it is dropped on says "taken" or "refused" over it, and gets "yours" back before it opens the tab. `InstanceTabs::drag()` knows three results: taken (the tab leaves), refused (it stays) and nobody (a new instance starts). What the drag itself reports counts for nothing: on X11 it comes before the other window has the drop, on Wayland a refusal comes back as a copy, and another program can report every action. So only a window of Chrono Text refuses, and every other program is nobody. `InstanceTabs` also refuses for the windows that were opened from the main window, such as Settings and Find.
219. `src/main_window_updates.cpp` makes the update of the library, `CUpdater` with `CUpdateSteps`: the check by itself, the dialog box of each step, and Restart, which
    leaves through Exit. The page General shows it through `CGeneralProgram::updater()`.
220. No window on top has a minimize button under KDE on X11: the library gives every `CDialog` the window type "utility" there, because KWin ignores the buttons a window asks for.
    `test_title_bars` opens the real windows under a KWin of its own, on X11 and on Wayland, with the library's `tests/under_kwin.sh` and `tests/window_manager.*`, and reads the
    buttons KWin gave them. With the variable PICTURES, a folder, it saves each window with its title bar.
221. The colours that only Chrono Text has stand in `src/ui-themes/ui-theme-dark.json` and `ui-theme-light.json`, under its own name in "applications" (D-002). `applicationColor("toolbar_red")`
    (`src/settings/application_color.*`) gives one of the table in use; its first call hands the two files to the library. `test_colors_in_code` fails on a colour in the code; what is no colour of
    the interface (paper, masks, the text's own colours) is named there with its reason.
222. Windows (step 38). What the two systems do differently stands in a file of its own with `_windows` behind its name, which
    `CMakeLists.txt` chooses: `character_conversion`, `file_attributes`, `file_identity`, `file_rename`, `replacing_file` (Qt's own QSaveFile loses the attributes and rights there), `desktop_programs`, `terminal`, `default_apps`, `file_types`, `file_types_page` and `accent_color`; a few lines in a file that is the same otherwise are behind `Q_OS_WIN`.
    DBus is not there. The settings are always a file, never the registry; only what Windows itself must know, the file types (226), is written there. The tests get a home folder and a Temp folder of their own in the build folder, and
    `tests/user_folders.h` leads the settings to the folder of each test. `build.bat program` makes the program with Qt beside it in `build-windows/staging`.
    A path is shown with `shownPath()` and goes to a function of Windows with `windowsPath()`, which also makes long ones work. `WindowsWords` (`src/windows_words.*`) is a translator that puts
    the words of Windows over those of the language in use. `theme_files::shipped()` leaves the font out of the two default themes there. `test_windows` and `test_windows_printing` are for
    Windows only; all other tests work with the line endings of Linux there (`tests/unix_line_endings.cpp`).
223. The Windows program and its setup. `cmake/windows_program.cmake` makes the icon from `art/chrono-text.svg` at every build with a small tool (`cmake/windows_icon.cpp`), puts it in the program with its version
    (`packaging/chrono-text.rc.in`), and writes the extensions of `data/langs.xml` and `data/more_langs.xml` in a list. `packaging/chrono-text.iss` (Inno Setup) makes the setup from the program with Qt beside it, registers those
    extensions, and lets Windows close a running Chrono Text, which keeps its texts through `commitDataRequest()`.
224. `src/view/kept_window_places.*`: the windows that are made anew each time they open, those for files, folders, colors and printing, call `keep(window, kind)` right before they show. It keeps size and place in the
    settings of the program under `window-places/<kind>` through `chrono::keepPlaceOfDialog()` of the library. The main window names the settings once; without settings, as in most tests, nothing is kept.
225. The sizes of the document tabs stand in `DocumentTabBar` (the height, the smallest width and the text). `TabRoomStyle` (`src/documents/tab_room_style.*`) lies between Fusion and the scaled style of the library, set by `Appearance`, and
    tells Qt for these tabs how much room there is between the border and what is in the tab, at the sides and above and below.
226. The file types of Windows. `FileTypesOfWindows` (`src/files_on_disk/file_types_windows.*`) takes an extension over by writing the ordinary default of the user, `HKCU\Software\Classes\.ext`, and keeps the program that stood there in
    `HKCU\Software\Chrono Text\Former programs`. One of all users (HKLM) isn't written down: it counts again once ours is gone. What the user chose in Windows (`UserChoiceLatest` of a newer Windows 11 first, then `UserChoice`; each counts only with its Hash) is read and never written. The
    program that opens an extension is worked out from the registry, in the order of Windows: the choice, the ordinary default, the first program that offers itself, the kind of file. `AssocQueryString` is asked only about the entry of a program,
    because asked about an extension it can make a key for it under `Explorer\FileExts`. The page keeps only the difference between the ticks and Windows, so a new state of Windows never loses a tick. The uninstall starts the program with
    `-give-back-file-types` before anything is removed. `test_file_types_windows` has made-up extensions and names of its own in the registry; the tests of the page work with a Windows in memory.
227. High contrast and Custom are themes of the library (`chrono::Theme`). `Appearance` says which of the four theme lists counts (`TextMode`); `application_color` hands the library a file for each of the two kinds of high contrast. Custom is
    `ui-themes/custom.json` in the settings folder; `CCustomUiTheme` of the library reads it, keeps an import until Apply and puts the former one back.
228. Themes of VS Code: the library reads a file (`vs_code_theme`), comments and all, and makes a `ColourTable` of its window colors (`vs_code_ui_colours`); `vs_code_editor_colors` (`src/editor_themes/`) makes a `LayeredTheme` of it.
    Both ask `VsCodeColours` of the library for a color: the file's own, else VS Code's default for that kind of theme. The defaults and the names for each role are in the library's
    `vs-code-ui-colours.json`, the names for each part of the text area in `data/vs-code-colors.json`, read by `vs_code_editor_table`; no color of VS Code is in the code. In an export the first of our parts with a name gives its color, those of the text before those of the window. `vs_code_export` writes both.
229. A language can have parts of the whole text area for itself: `LanguageValues::general`, complete in `LexerTheme::globals`. `TextTheme::of(language)` is the theme as a text in that language shows it, and `TextStyler::theme(language)`
    keeps those that differ. Whatever paints in or beside a text asks for the theme of the language that the document shows; `themeChanged()` also comes when a document gets a language with such parts, or loses it.
230. A border of a part (`PartValues::border`, "border" in a theme file) goes through the same layers as a color; which parts can have one stands in `data/editor-theme-parts.json`. One indicator of Scintilla has one color for its inside and
    its outline, so a frame is an indicator of its own beside that of the background (`src/highlights/mark_look`), with alternating values, so that two words that touch have a frame each. The marks have a second overlay for it (`text_marks`).
    Scintilla draws the current line with a background or a frame, never both, so `TextArea` (`src/documents/text_area`) paints the frame itself after Scintilla has painted.
231. `ExistingThemeDialog` (`src/theme_editor/`) is the one question for an imported theme whose name exists. Every import asks it with `fileFor()`, which gives the name of the file, or nothing. Settings from the same file
    that choose a renamed theme get the new name (`ChronoTextParts::nameThemes`).
232. The three files with shortcuts stand in `data/keyboard-shortcuts/` under neutral names; CMakeLists.txt puts them in `keyboard-shortcuts/` beside the program under the names that the user sees. The name of the reference program stands in `src/import_export/reference_program.h` only, and CMakeLists.txt reads it there.
    They were made once from the default keys, `ready_made_shortcuts` and the descriptions of the reference program. A changed default key also changes `chrono-text.json` and `DIFFERENCES.md`: `test_shortcut_sets` fails until the first one follows.
233. `vs-code.json` and `reference-program.xml` have the formats of those programs and are read as any file of a user. `keybindings_file::isComplete()` recognizes a file that holds the whole set of `ready_made_shortcuts` by its lines: then no question comes, and `Base::Complete` gives a command only the keys of the file.
    `tests/data/shortcut-sets/` has the keys that both files must give, in our own format. CMakeLists.txt empties `keyboard-shortcuts/` in the build folder at each configure, so that no former file gets into a package; the Windows setup deletes the .json of 2.0.193 and 2.0.194 (`windows-former-file.txt`, from `cmake/windows_program.cmake`).
234. `theme_editor/theme_target_dialog` asks for which program a theme is exported (`ThemeTarget`). `ThemeEditorWindow::exportTheme()` takes the format, the kind in the window for saving and the end of the file name from that answer; `ThemeFileDialogs` holds both windows, so a test can put its own in their place.
235. `src/user_languages/` holds the languages of the user without any window. `UserLanguages` is the one list of them, with the folder of their files; `user_language_file` reads and writes the XML and changes only the element of its own language in a file; `LanguageRules` is a language made ready
    for coloring; `LanguageScanner` gives the style of every byte and the level of every line; `user_language_lexer` puts those in Scintilla. The state of a line is a number for the whole stack of what is open there (`LanguageStates`), or "unknown" when the scanner looked over a line end: the lexer then starts further up.
236. A language of the user has the key "user:" and its name in a tab, a theme and a session (`language_key.h`); "user:" alone is the one without a name. `layered_theme::complete()` adds a lexer "user" with the look of every such language that the theme says nothing about, and `TextTheme::lexer()` falls back to it.
237. `ThemeLanguages` changes the look in the themes: a preview is laid over the theme in use (`TextStyler::showLanguage()`), and what is kept goes into the file of the theme and, through `ThemeChanges::changeSaved()`, into an open Theme Editor. `UserLanguageCommands` is what a user does with a language: it does the file, the themes and the open texts together.
238. `src/language_editor/` holds the windows. `LanguageTabs` makes its fields from the lists of `UserLanguage`; each field gives a change of the language (`LanguageChange`) and has a function that shows it (`LanguageShower`). `LanguageEditorWindows` puts the one `LanguageEditor` in its own window or in a `DockPanel`.
239. The import takes the languages after the themes (`FilePart::UserLanguages`, the shared library), because their colors go into the theme that is in use then.
240. Compare is `src/compare/`. `compareTexts()` (`compared_lines`) knows only bytes: `sequence_match` finds the longest row of equal lines, `block_places` puts a block at the best of its possible places, `line_partners` pairs lines that are alike by their `line_words`. It runs beside the program (`compare_run`).
    `compare_lines`, built with the tests, prints the mark, the partner and the lit parts of every line of two files.
241. `Comparisons` holds all comparisons and `TabHomes` where their tabs belong; `DocumentTabs::homeLists()` gives the session the tabs as they stand without a comparison, and without temporary tabs. A `Comparison` marks the lines with markers and an indicator of Scintilla, so the marks move with the text; changes that come at once are gathered in `LineMoves` and worked in together.
242. Empty space is never in the text. `LineGaps` makes it from annotations without text and paints over them; two text areas with one document can differ. An annotation can't stand above line 1, so `CompareView` gives the text area less height there: `TextStack` starts it lower. Scintilla paints wrongly when its viewport doesn't start
    at the top of its widget, so the room is outside the widget. Every place in `CompareView` is a row of the whole, and one rule, before each level pair the higher side gives the lower one the difference, covers wrapping, folding and hidden lines.
243. `committed_text` and `git_objects` read a repository themselves: loose objects, packs with deltas, borrowed objects, worktrees, and the list of files of SVN through Qt's SQLite. `local_place` refuses a path in a repository that leads to another computer. Repositories with reftable are not read.
244. `CompareLook` colors one text area for as long as it lives and changes only there the letters that would be hard to read; printing asks it for the colors of the theme. The six looks are parts of a theme (`own_parts`), with values in the two root themes and the two of high contrast.
