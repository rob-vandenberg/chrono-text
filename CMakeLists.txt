cmake_minimum_required(VERSION 3.16)
project(chrono-text VERSION 2.0.202 LANGUAGES CXX)

# --- Version ------------------------------------------------------------
# CMakeLists.txt 2.0.202
# --- Version history ----------------------------------------------------
# v2.0.202: Only the version
# v2.0.201: test_place_after_modes
# v2.0.200: Library 7.1.114
# v2.0.199: test_shift_and_signs; library 7.1.113
# v2.0.198: Compare: src/compare, line_gaps, text_stack, sample_compare, compare_page, Qt's Sql; test_compare, test_compare_repositories, test_compare_view, compare_lines
# v2.0.197: User Defined Languages: src/user_languages, src/language_editor, test_user_languages, test_language_editor, language_styles; library 7.1.112
# v2.0.196: The Theme Editor asks for which program a theme is exported: theme_target_dialog; library 7.1.111
# v2.0.195: The files with shortcuts of the two other programs have the formats of those programs
# v2.0.194: Ctrl+Shift+R starts and stops recording, the Import window names the program; library 7.1.110
# v2.0.193: Three files with shortcuts for Import... in Keyboard Shortcuts, test_shortcut_sets; library 7.1.109
# v2.0.192: Preferences and Keyboard Shortcuts are as small as 760 x 600 in every language; test_smallest_window; library 7.1.108
# v2.0.191: The title bar of the Import window names the file; library 7.1.107
# v2.0.190: Moving stripes while an update is installed; library 7.1.106
# v2.0.189: Activate theme after import in File > Import...; library 7.1.105
# v2.0.188: Preview in File > Import...; library 7.1.104
# v2.0.187: One import and one export for every Chrono program; library 7.1.103
# v1.3.186: High contrast, and Custom with the UI colors of an imported VS Code theme; library 7.1.102
# v1.3.185: Installing changes no program: the launcher names plain text alone
# v1.3.184: A list or a table on a page keeps PgUp and PgDn; library 7.1.101
# v1.3.183: The kinds of file of the package for the tests
# v1.3.182: File types on Windows with tick boxes that work: file_types_windows, test_file_types_windows; library 7.1.100
# v1.3.181: Smaller tabs
# v1.3.180: Every window for files, folders, colors and printing opens where it was left
# v1.3.179: Only the version
# v1.3.178: Only the version
# v1.3.177: Only the version
# v1.3.176: Twelve more languages, a Japanese font; chrono-cpp-library 7.1.98
# v1.3.175: The Windows program has its icon and version, and a setup
# v1.2.174: What works with the desktop on Windows
# v1.2.173: chrono-cpp-library 7.0.95
# v1.2.172: Chrono Text builds on Windows with its tests; chrono-cpp-library 7.0.94
# v1.2.171: chrono-cpp-library 7.0.93
# v1.2.170: chrono-cpp-library 7.0.92
# v1.2.169: chrono-cpp-library 7.0.91
# v1.2.168: chrono-cpp-library 7.0.90
# v1.2.167: chrono-cpp-library 7.0.88
# v1.2.166: Only the version
# v1.2.165: Only the version
# v1.2.164: chrono-cpp-library 7.0.87
# v1.2.163: Only the version
# v1.2.162: chrono-cpp-library 7.0.86
# v1.2.161: src/ui-themes; test_colors_in_code; chrono-cpp-library 7.0.84
# v1.2.160: src/editor_themes, the sections of Settings, desktop_programs, the test files in tests/data; chrono-cpp-library 7.0.83
# v1.2.159: The chrono-cpp-library 6.0.82: no minimize button in the title bar of anything on top; test_title_bars
# v1.2.158: The title Text area font on Settings > Text area > Theme
# v1.2.157: The documents brought up to date; no code changed
# v1.2.156: The chrono-cpp-library 5.1.80: its dialog boxes and windows, and our own modal; test_dialog_boxes
# v1.2.155: The program uses the themes with layers; the theme files of before are only with the tests; test_escape_sequences
# v1.2.154: Editor themes with layers: the table of all parts, the root themes and the shipped themes as JSON; the theme files of before are with the tests
# v1.1.153: The chrono-cpp-library 5.0.72: the windows take the colours of its new built-in themes
# v1.1.152: The desktop entry names every text file type, for Open With (decision 273); test_desktop_file_types
# v1.0.151: The chrono-cpp-library 2.2.11: one loop draws every tick mark; list rows divide their room (decision 270); test_list_room
# v1.0.150: The chrono-cpp-library 2.2.10: the rows of the Settings list scale exactly with the window
# v1.0.149: The Theme Editor has tick boxes for Font family and Font size; a ticked value starts from what it showed grey
# v1.0.148: line_height becomes line_spacing
# v1.0.147: Font size (Settings) and Size (Theme Editor) are number fields of 4 to 72 points, applied at once; FontSizeList
#           is gone
# v1.0.146: The library 2.2.8: the names of days and months follow the program's language; the date together at the top,
#           the legend at the right edge, the heading Short date
# v1.0.145: The library 2.1.4: the short date can have a format of the user's own (Custom)
# v1.0.144: The grey button of the own toolbar color shows the color that is chosen
# v1.0.143: Export takes the themes for light and dark mode; a factory reset keeps the own themes; the library 2.0.3
# v1.0.142: A margin without its background has that of the margin in Chrono Dark or Chrono Light
# v1.0.141: Chrono Dark: the four margins are 1E1E1E
# v1.0.140: Regional Formats in the comment on the library
# v1.0.139: The library 2.0.2: Localization is called Regional Formats
# v1.0.138: The library 1.1.1; version bump to test the update
# v1.0.137: TLS for the update; first window 1000 x 800; text area scaling starts at +1
# v1.0.136: Version bump to test the update
# v1.0.135: The library 1.1.0, with the update; main_window_updates.cpp
# v1.0.134: The Chrono C++ library through FetchContent, from its tag on GitHub or the folder beside the project
# v1.0.133: The shared code comes from the Chrono C++ library
# v0.3.132: Keyboard Shortcuts 760 x 600, the Theme Editor 840 x 790; a shorter All languages sample
# v0.3.131: The Settings window starts at 760 x 600 and goes no smaller
# v0.3.130: Find in Files in the tray menu
# v0.3.129: The language list of Indentation fills its group
# v0.3.128: Settings › Window › Multi-instance; unsaved tabs between instances
# v0.3.127: Tabs between instances; test_tabs_between_instances
# v0.3.126: More than one instance; test_more_instances
# v0.2.125: The system tray and the sounds; test_system_tray
# v0.2.124: The version
# v0.2.123: The version
# v0.2.122: The version
# v0.2.121: The version
# v0.2.120: The version
# v0.2.119: The version
# v0.2.118: The version
# v0.2.117: The version
# v0.2.116: The fonts Source Code Pro and Roboto Mono; the list of fonts
# v0.2.115: The font, size and line height of Settings; test_text_font and test_installed_fonts
# v0.2.114: The height of the lines, the installed fonts and the fonts of Cascadia
# v0.2.113: The question about a key in use is as wide as its text
# v0.2.112: The underlined letters
# v0.2.111: The question about a key in use
# v0.2.110: The ends of the rows of a list of sections
# v0.2.109: The texts of replace steps
# v0.2.108: Edit Macros, test_edit_macros
# v0.2.107: Macros: searches, many runs and the import, test_macro_runs
# v0.2.106: Macros, test_macros
# v0.2.105: The choices of an import of shortcuts
# v0.2.104: The shortcuts of another editor, test_vs_code_shortcuts
# v0.2.103: Shortcuts of two keys in a row, test_key_pairs and test_theme_editor_parts
# v0.2.102: The search field and the list of sections are one
# v0.2.101: A tick box for every color of a theme
# v0.2.100: The sample of the Theme Editor has the margins and everything that a theme colors
# v0.2.99: Parts of the text area that only our themes have
# v0.2.98: The colors of normal text where a theme has none, and pages that are never too wide
# v0.2.97: Export and Import in files for the settings, the shortcuts and the themes
# v0.2.96: Keyboard Shortcuts is a window of its own
# v0.2.95: Brackets that belong together light up; Text Direction is gone
# v0.2.94: Mark
# v0.2.93: File types and the folder of the settings
# v0.2.92: Backup, large files and dropped files
# v0.2.91: Printing, with Qt PrintSupport; no test can reach a printer
# v0.2.90: Session files and Restore Previous Session
# v0.2.89: The file on disk: where it is, Rename, Move to Trash
# v0.2.88: The menu bar can be hidden, with its buttons
# v0.2.87: The toolbar with its drawings
# v0.2.86: Function List, with its definition files
# v0.2.85: Folder as Workspace
# v0.2.84: Document List and Document Map
# v0.2.83: Two areas of tabs and test_tab_areas
# v0.2.82: The folder src/tabs and test_tabs
# v0.2.81: The View menu: the modes of the window, the browsers, Summary and Monitoring
# v0.2.80: The View menu: symbols, word wrap, folding and hidden lines
# v0.2.79: Auto-Completion, with the definition files of the languages
# v0.2.78: The Character Panel and the Clipboard History
# v0.2.77: Several selections, automatic indent, and selecting between two characters
# v0.2.76: Comments, inserting, clipboard, On Selection, Paste Special and Read-Only
# v0.2.75: The Edit menu: Indent, Convert Case, Line Operations and Blank Operations
# v0.2.74: Replace in Files
# v0.2.73: Find in Files
# v0.2.72: The list of search results
# v0.2.71: The same word elsewhere, matching tags and links
# v0.2.70: Bookmarks and changed lines
# v0.2.69: The search commands that go to a place
# v0.1.68: A dropdown of the parts in the Theme Editor
# v0.1.67: The dot for pending changes
# v0.1.66: Export and Import of the settings
# v0.1.65: Markdown, Dart, Zig and F#
# v0.1.64: Samples and plain names for all languages
# v0.1.63: The user's own keywords and extensions
# v0.1.62: The theme at the top right of the Theme Editor
# v0.1.61: The user's own themes
# v0.1.60: The Theme Editor and its samples
# v0.1.59: Clearer names in Settings
# v0.1.58: The colors and fonts of the styles; test_styles
# v0.1.57: The settings that were missing, the file types; test_missing_settings and test_save_dialog
# v0.1.56: The sections Languages and Printing of Settings; test_settings_of_languages
# v0.1.55: The section Files of Settings; test_settings_of_files
# v0.1.54: The section Window of Settings; test_settings_of_window
# v0.1.53: The Settings window stays above the main window
# v0.1.52: Custom texts; test_custom_texts
# v0.1.51: The version only
# v0.1.50: Regular expressions, with Boost.Regex from third_party
# v0.1.49: Replace
# v0.1.48: Menus and lists open inside the window
# v0.1.47: The place in each tab
# v0.1.46: The menu of the status bar
# v0.1.45: Find, with Settings > Search
# v0.1.44: The version only
# v0.1.43: The rules of editing, the pages of the section Editing and their tests
# v0.0.42: The version only
# v0.0.41: The version only
# v0.0.40: The look of the text area; the pages of Appearance
# v0.0.39: StatusBarSections
# v0.0.38: The buttons of open tabs follow the UI scaling
# v0.0.37: MenuBarKeys; test_menu_keys
# v0.0.36: CSectionKeys; test_settings_keys
# v0.0.35: test_desktop_fonts
# v0.0.34: The search field of the Settings window; test_settings_search
# v0.0.33: The Localization section; test_localization
# v0.0.32: The Appearance section; test_settings_appearance
# v0.0.31: The Keyboard shortcuts section; test_keyboard_shortcuts
# v0.0.30: Outlines of buttons above 100%; the default language
# v0.0.29: The General section, the Settings menu; test_settings_general
# v0.0.28: CSectionsWindow, CSettingsSection and CSettingsWindow; test_settings_window
# v0.0.27: The tab state icons of dark mode
# v0.0.26: The Column Editor; test_column_numbers, test_column_editor
# v0.0.25: Begin/End Select and the Column Mode Tip
# v0.0.24: Column editing; test_column_editing
# v0.0.23: EOL conversion; test_eol_conversion
# v0.0.22: The user's own extensions from the theme
# v0.0.21: The named global colours, light and dark
# v0.0.20: The text coloured by the theme
# v0.0.19: The theme files and their reading
# v0.0.18: The container build copies data/
# v0.0.17: An opened file replaces a lone unchanged new tab
# v0.0.16: The languages and the shipped langs.xml
# v0.0.15: The status bar
# v0.0.14: The encodings, with uchardet from the system (pkg-config)
# v0.0.13: The session store
# v0.0.12: The recent files list
# v0.0.11: The documents in tabs and the File menu's commands, with their test
# v0.0.10: The keys of the UI scaling
# v0.0.9: The room around menu items scales (scaled_style.cpp); the version only
# v0.0.8: The About box, the license file and the menu "?"
# v0.0.7: The window place, the dialog helper and the single instance
# v0.0.6: The theme, the UI scaling, the fonts, the icon sets and CMessageBox
# v0.0.5: The language switch, the application setup and the translations
# v0.0.4: The window icon from art/, the install rule and the switch that leaves the tests out of a release build
# v0.0.3: The text area's key table
# v0.0.2: The program, its libraries Scintilla and Lexilla, and its tests
# v0.0.1: Initial release

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

option(CHRONO_TEXT_BUILD_TESTS "Build the tests" ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets PrintSupport Sql Svg Network Core5Compat LinguistTools)
if(NOT WIN32)
    find_package(Qt6 REQUIRED COMPONENTS DBus)
    set(CHRONO_TEXT_DESKTOP_LIBRARIES Qt6::DBus)
endif()
if(CHRONO_TEXT_BUILD_TESTS)
    find_package(Qt6 REQUIRED COMPONENTS Test)
endif()

if(MSVC)
    set(CHRONO_TEXT_WARNINGS /W4)
    # The source files are UTF-8; <windows.h> takes the names min and max otherwise
    add_compile_options(/utf-8 /bigobj)
    add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN)
    add_link_options(/STACK:8388608)  # what a program has on Linux: a regular expression can go deep
else()
    set(CHRONO_TEXT_WARNINGS -Wall -Wextra -Wpedantic)
endif()

include(cmake/scintilla.cmake)
include(cmake/lexilla.cmake)
include(cmake/uchardet.cmake)

# The Chrono C++ library: the windows with sections, the dialog box, the About box, the look and scaling, pop-up
# placement, Regional Formats and restart (its README.md).
# It comes from its own repository at the version below, by itself: one clone of Chrono Text is enough to build it.
# Where the library's own folder stands beside the project folder, that folder is used instead, without a download.
include(FetchContent)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)  # the files of the archive get the time of the download
endif()
FetchContent_Declare(chrono_cpp_library
    URL https://github.com/rob-vandenberg/chrono-cpp-library/archive/refs/tags/7.1.114.tar.gz
    URL_HASH SHA256=75199de9eafa791e774fd0689f59e10a6e98c8d52a12084947b1279803848a9b)
if(NOT DEFINED FETCHCONTENT_SOURCE_DIR_CHRONO_CPP_LIBRARY AND EXISTS "${CMAKE_SOURCE_DIR}/../chrono-cpp-library/CMakeLists.txt")
    set(FETCHCONTENT_SOURCE_DIR_CHRONO_CPP_LIBRARY "${CMAKE_SOURCE_DIR}/../chrono-cpp-library")
endif()
FetchContent_MakeAvailable(chrono_cpp_library)
# After the library, whose texts it gathers too
include(cmake/translations.cmake)

# The program's own code, shared by the program and its tests
add_library(chrono_text_core STATIC
    src/application_arguments.cpp
    src/application_setup.cpp
    src/fixed_places.cpp
    src/language_switch.cpp
    src/user_languages/language_fields.cpp
    src/user_languages/language_looks.cpp
    src/user_languages/language_rules.cpp
    src/user_languages/language_scanner.cpp
    src/user_languages/theme_languages.cpp
    src/user_languages/user_language_commands.cpp
    src/user_languages/user_language_file.cpp
    src/user_languages/user_language_lexer.cpp
    src/user_languages/user_languages.cpp
    src/compare/block_places.cpp
    src/compare/committed_text.cpp
    src/compare/compare_commands.cpp
    src/compare/compare_look.cpp
    src/compare/compare_run.cpp
    src/compare/compare_settings.cpp
    src/compare/compare_sign.cpp
    src/compare/compare_view.cpp
    src/compare/compared_lines.cpp
    src/compare/comparison.cpp
    src/compare/comparisons.cpp
    src/compare/git_objects.cpp
    src/compare/line_moves.cpp
    src/compare/line_partners.cpp
    src/compare/line_words.cpp
    src/compare/local_place.cpp
    src/compare/navigation_bar.cpp
    src/compare/old_text.cpp
    src/compare/sequence_match.cpp
    src/compare/tab_homes.cpp
    src/language_editor/existing_language_dialog.cpp
    src/language_editor/language_boxes.cpp
    src/language_editor/language_editor.cpp
    src/language_editor/language_editor_windows.cpp
    src/language_editor/language_name_dialog.cpp
    src/language_editor/language_style_dialog.cpp
    src/language_editor/language_tabs.cpp
    src/license_file.cpp
    src/single_instance.cpp
    src/instance_start.cpp
    src/tabs/instance_tabs.cpp
    src/system_tray.cpp
    src/sounds.cpp
    src/settings/appearance.cpp
    src/settings/installed_fonts.cpp
    src/settings/application_color.cpp
    src/settings/color_square.cpp
    src/settings/settings_folder.cpp
    src/main_window.cpp
    src/main_window_updates.cpp
    src/menu_builder.cpp
    src/scale_keys.cpp
    src/text_area_keys.cpp
    src/document_list/chosen_tabs.cpp
    src/document_list/document_list.cpp
    src/document_list/document_list_panel.cpp
    src/workspace/folder_reader.cpp
    src/workspace/folder_tree.cpp
    src/workspace/workspace_panel.cpp
    src/function_list/function_definition.cpp
    src/function_list/function_finder.cpp
    src/function_list/function_list.cpp
    src/function_list/function_list_panel.cpp
    src/function_list/function_model.cpp
    src/function_list/function_search.cpp
    src/printing/print_commands.cpp
    src/printing/print_line.cpp
    src/printing/print_settings.cpp
    src/printing/print_spool.cpp
    src/printing/print_styles.cpp
    src/printing/print_variables.cpp
    src/printing/text_printer.cpp
    src/sessions/code_pages.cpp
    src/sessions/session_commands.cpp
    src/sessions/session_dialogs.cpp
    src/sessions/session_file.cpp
    src/files_on_disk/desktop_opener.cpp
    src/files_on_disk/disk_commands.cpp
    src/files_on_disk/file_drops.cpp
    src/files_on_disk/rename_window.cpp
    src/menu_bar_view.cpp
    src/tabs/tab_buttons.cpp
    src/panels/text_command_keys.cpp
    src/toolbar/toolbar.cpp
    src/toolbar/toolbar_button.cpp
    src/toolbar/toolbar_drawing.cpp
    src/toolbar/toolbar_look.cpp
    src/toolbar/toolbar_row.cpp
    src/document_map/document_map.cpp
    src/document_map/document_map_panel.cpp
    src/document_map/map_picture.cpp
    src/document_map/map_preview.cpp
    src/documents/document.cpp
    src/documents/document_file.cpp
    src/documents/document_tab_bar.cpp
    src/documents/tab_room_style.cpp
    src/documents/document_tabs.cpp
    src/documents/pending_changes_dot.cpp
    src/documents/file_commands.cpp
    src/documents/file_dialogs.cpp
    src/documents/questions.cpp
    src/documents/recent_files.cpp
    src/documents/recent_files_menu.cpp
    src/documents/session_store.cpp
    src/documents/text_place.cpp
    src/documents/encodings.cpp
    src/documents/encoding_detection.cpp
    src/documents/encoding_commands.cpp
    src/documents/encoding_menu.cpp
    src/documents/document_status_bar.cpp
    src/documents/status_bar_sections.cpp
    src/documents/status_bar_menu.cpp
    src/documents/languages.cpp
    src/documents/large_files.cpp
    src/documents/old_version.cpp
    src/editor_themes/derived_styles.cpp
    src/editor_themes/layered_theme.cpp
    src/editor_themes/older_themes.cpp
    src/editor_themes/theme_files.cpp
    src/editor_themes/standard_colors.cpp
    src/editor_themes/theme_conversion.cpp
    src/editor_themes/theme_json.cpp
    src/editor_themes/theme_parts.cpp
    src/editor_themes/own_parts.cpp
    src/editor_themes/part_colors.cpp
    src/editor_themes/text_theme.cpp
    src/character_panel/character_list.cpp
    src/character_panel/character_panel.cpp
    src/clipboard_history/clipboard_history.cpp
    src/clipboard_history/clipboard_panel.cpp
    src/completion/auto_completion.cpp
    src/completion/completion_list.cpp
    src/completion/completion_rules.cpp
    src/completion/function_call.cpp
    src/completion/known_words.cpp
    src/completion/pair_closer.cpp
    src/completion/parameter_box.cpp
    src/completion/path_finder.cpp
    src/completion/suggestions.cpp
    src/completion/word_finder.cpp
    src/editor_themes/all_styles.cpp
    src/editor_themes/theme_changes.cpp
    src/editor_themes/theme_export.cpp
    src/editor_themes/vs_code_editor_table.cpp
    src/editor_themes/vs_code_editor_colors.cpp
    src/editor_themes/vs_code_export.cpp
    src/documents/own_words.cpp
    src/editor_themes/theme_folder.cpp
    src/theme_editor/theme_editor_window.cpp
    src/theme_editor/edited_theme.cpp
    src/theme_editor/style_names_a_to_e.cpp
    src/theme_editor/style_names_f_to_o.cpp
    src/theme_editor/style_names_p_to_z.cpp
    src/theme_editor/style_names.cpp
    src/theme_editor/existing_theme_dialog.cpp
    src/theme_editor/theme_name_dialog.cpp
    src/theme_editor/theme_target_dialog.cpp
    src/theme_editor/theme_page.cpp
    src/theme_editor/theme_sample.cpp
    src/theme_editor/user_language_sample.cpp
    src/theme_editor/sample_compare.cpp
    src/theme_editor/sample_marks.cpp
    src/theme_editor/sample_pieces.cpp
    src/theme_editor/sample_spot.cpp
    src/documents/lexer_setup.cpp
    src/documents/text_styler.cpp
    src/documents/escape_sequence_lexer.cpp
    src/documents/line_gaps.cpp
    src/documents/line_spacing.cpp
    src/documents/text_font.cpp
    src/documents/text_scaling.cpp
    src/documents/text_area.cpp
    src/documents/text_look.cpp
    src/documents/line_numbers.cpp
    src/documents/editing_rules.cpp
    src/documents/mouse_rules.cpp
    src/documents/text_editing.cpp
    src/documents/whole_line.cpp
    src/documents/language_menu.cpp
    src/documents/line_ending_menu.cpp
    src/documents/column_editing.cpp
    src/documents/control_characters.cpp
    src/documents/auto_indent.cpp
    src/documents/begin_end_select.cpp
    src/documents/character_pair.cpp
    src/documents/tags.cpp
    src/documents/bookmarks.cpp
    src/documents/changed_lines.cpp
    src/documents/margin_marks.cpp
    src/documents/column_mode_tip.cpp
    src/documents/column_numbers.cpp
    src/documents/column_editor.cpp
    src/keyboard_commands.cpp
    src/custom_texts/custom_text_dialog.cpp
    src/custom_texts/key_rows.cpp
    src/macros/macro_commands.cpp
    src/macros/macro_player.cpp
    src/macros/macro_recorder.cpp
    src/macros/macro_step.cpp
    src/macros/macros.cpp
    src/macros/recordable_commands.cpp
    src/macros/save_macro_window.cpp
    src/macros/text_places.cpp
    src/documents/recording_sign.cpp
    src/documents/replacing_file.h
    src/custom_texts/custom_text_inserter.cpp
    src/custom_texts/custom_text_list.cpp
    src/custom_texts/custom_texts.cpp
    src/custom_texts/text_words.cpp
    src/menu_bar_keys.cpp
    src/settings_pages/settings_page.cpp
    src/settings_pages/appearance_section.cpp
    src/settings_pages/completion_page.cpp
    src/settings_pages/editing_section.cpp
    src/settings_pages/indentation_page.cpp
    src/settings_pages/typing_page.cpp
    src/settings_pages/theme_choice_page.cpp
    src/settings_pages/font_family_list.cpp
    src/settings_pages/caret_page.cpp
    src/settings_pages/margins_page.cpp
    src/settings_pages/compare_page.cpp
    src/settings_pages/highlighting_page.cpp
    src/settings_pages/special_characters_page.cpp
    src/preferences.cpp
    src/search/brackets.cpp
    src/search/character_range.cpp
    src/search/character_range_window.cpp
    src/search/extended_text.cpp
    src/search/find_settings.cpp
    src/search/find_window.cpp
    src/search/finder.cpp
    src/search/finder_replace.cpp
    src/search/text_replace.cpp
    src/search/go_to_window.cpp
    src/search/history_field.cpp
    src/search/incremental_bar.cpp
    src/search/incremental_search.cpp
    src/search/match_background.cpp
    src/panels/dock_panel.cpp
    src/search_results/find_all.cpp
    src/search_results/find_in_files.cpp
    src/search_results/found_file.cpp
    src/search/file_filters.cpp
    src/search/file_walk.cpp
    src/search/finder_files.cpp
    src/search/search_progress_window.cpp
    src/documents/text_file.cpp
    src/edit_commands/blank_operations.cpp
    src/edit_commands/comments.cpp
    src/edit_commands/document_commands.cpp
    src/edit_commands/insert_text.cpp
    src/edit_commands/read_only_commands.cpp
    src/edit_commands/selected_path.cpp
    src/edit_commands/selected_text.cpp
    src/search/internet_search.cpp
    src/search/multi_select.cpp
    src/edit_commands/edit_commands.cpp
    src/edit_commands/letter_case.cpp
    src/edit_commands/line_block.cpp
    src/edit_commands/line_marks.cpp
    src/edit_commands/line_operations.cpp
    src/edit_commands/line_order.cpp
    src/edit_commands/split_lines.cpp
    src/search_results/files_run.cpp
    src/search_results/replace_in_files.cpp
    src/search_results/replace_in_text.cpp
    src/search_results/found_text.cpp
    src/search_results/moving_places.cpp
    src/search_results/result_list.cpp
    src/search_results/result_look.cpp
    src/search_results/results_panel.cpp
    src/search_results/search_in_results_window.cpp
    src/search_results/text_in_memory.cpp
    src/search/text_in_view.cpp
    src/highlights/bracket_light.cpp
    src/highlights/bracket_look.cpp
    src/highlights/mark_look.cpp
    src/highlights/bracket_lights.cpp
    src/highlights/highlight_rules.cpp
    src/highlights/link_finder.cpp
    src/highlights/matching_tags.cpp
    src/highlights/partner_search.cpp
    src/highlights/same_word.cpp
    src/highlights/tag_finder.cpp
    src/highlights/text_highlights.cpp
    src/highlights/text_links.cpp
    src/highlights/view_highlight.cpp
    src/search/finder_mark.cpp
    src/search/match_counter.cpp
    src/search/regular_expression.cpp
    src/search/result_line.cpp
    src/search/search_options.cpp
    src/search/search_step.cpp
    src/search/finder_macros.cpp
    src/macros/play_guard.cpp
    src/macros/macro_runs.cpp
    src/macros/text_commands.cpp
    src/macros/replace_texts_window.cpp
    src/macros/run_macro_window.cpp
    src/macros/step_names.cpp
    src/macros/edited_macros.cpp
    src/macros/step_list.cpp
    src/macros/edit_macros_window.cpp
    src/macros/macro_page.cpp
    src/documents/file_window_choices.cpp
    src/import_export/added_macros.cpp
    src/import_export/merged_macros.cpp
    src/search/text_search.cpp
    src/settings_pages/search_page.cpp
    src/import_export/added_shortcuts.cpp
    src/import_export/command_numbers.cpp
    src/import_export/imported_shortcuts.cpp
    src/import_export/chrono_text_parts.cpp
    src/import_export/older_export.cpp
    src/import_export/theme_object.cpp
    src/import_export/merged_keys.cpp
    src/import_export/keybinding_keys.cpp
    src/import_export/keybindings_file.cpp
    src/import_export/ready_made_shortcuts.cpp
    src/import_export/shortcuts_file.cpp
    src/settings_pages/tabs_page.cpp
    src/settings_pages/toolbar_and_menus_page.cpp
    src/settings_pages/multi_instance_page.cpp
    src/settings_pages/window_section.cpp
    src/settings_pages/files_page.cpp
    src/settings_pages/language_fields.cpp
    src/settings_pages/languages_page.cpp
    src/settings_pages/language_list.cpp
    src/settings_pages/color_button.cpp
    src/settings_pages/color_choice.cpp
    src/settings_pages/printing_page.cpp
    src/settings_pages/files_section.cpp
    src/settings_pages/startup_page.cpp
    src/settings_pages/opening_page.cpp
    src/settings_pages/new_files_page.cpp
    src/settings_pages/backup_page.cpp
    src/settings_pages/recent_files_page.cpp
    src/settings_pages/large_files_page.cpp
    src/documents/tab_settings.cpp
    src/documents/file_settings.cpp
    src/documents/file_types.cpp
    src/documents/save_dialog.cpp
    src/documents/language_settings.cpp
    src/menus/settings_menu.cpp
    src/menus/macro_menu.cpp
    src/menus/language_menu.cpp
    src/menus/file_menu.cpp
    src/menus/edit_menu.cpp
    src/marks/mark_commands.cpp
    src/marks/marker.cpp
    src/marks/text_marks.cpp
    src/menus/search_menu.cpp
    src/menus/view_menu.cpp
    src/menus/encoding_menu.cpp
    src/menus/help_menu.cpp
    src/tabs/area_commands.cpp
    src/tabs/area_splitter.cpp
    src/tabs/tab_area.cpp
    src/tabs/tab_board.cpp
    src/tabs/tab_commands.cpp
    src/tabs/tab_look.cpp
    src/tabs/tab_menu.cpp
    src/tabs/tab_preview.cpp
    src/tabs/tab_switcher.cpp
    src/tabs/text_stack.cpp
    src/view/browsers.cpp
    src/view/file_monitor.cpp
    src/view/file_view_commands.cpp
    src/view/fold_margin.cpp
    src/view/folding.cpp
    src/view/hidden_lines.cpp
    src/view/kept_window_places.cpp
    src/view/shown_symbols.cpp
    src/view/summary_window.cpp
    src/view/text_summary.cpp
    src/view/view_commands.cpp
    src/view/window_modes.cpp
)
# What each system does in its own way
if(WIN32)
    target_sources(chrono_text_core PRIVATE src/documents/character_conversion_windows.cpp src/documents/file_attributes_windows.cpp src/documents/file_identity_windows.cpp
        src/documents/replacing_file_windows.cpp src/files_on_disk/default_apps_windows.cpp src/files_on_disk/file_types_windows.cpp src/files_on_disk/desktop_programs_windows.cpp src/files_on_disk/file_rename_windows.cpp
        src/files_on_disk/terminal_windows.cpp src/files_on_disk/windows_path.cpp src/settings_pages/file_types_page_windows.cpp src/toolbar/accent_color.h src/toolbar/accent_color_windows.cpp src/windows_words.cpp)
    find_package(Qt6 REQUIRED COMPONENTS PrintSupportPrivate)
    target_link_libraries(chrono_text_core PRIVATE Qt6::PrintSupportPrivate advapi32 dwmapi gdi32 ole32 shell32 shlwapi)
else()
    target_sources(chrono_text_core PRIVATE src/documents/character_conversion.cpp src/documents/file_attributes.cpp src/documents/file_identity.cpp src/files_on_disk/desktop_programs.cpp
        src/files_on_disk/file_associations.cpp src/files_on_disk/file_rename.cpp src/files_on_disk/terminal.cpp src/settings_pages/file_types_page.cpp src/toolbar/accent_color.cpp)
endif()
target_include_directories(chrono_text_core PUBLIC src)
# Boost.Regex only, without the rest of Boost: its unchanged source, of which the headers are all it needs
target_include_directories(chrono_text_core SYSTEM PRIVATE third_party/boost-regex/include)
target_compile_definitions(chrono_text_core PUBLIC CHRONO_TEXT_VERSION="${PROJECT_VERSION}")
target_compile_options(chrono_text_core PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(chrono_text_core PUBLIC chrono_cpp Qt6::Widgets Qt6::PrintSupport Qt6::Sql Qt6::Svg Qt6::Network ${CHRONO_TEXT_DESKTOP_LIBRARIES} scintilla_qt lexilla ${UCHARDET_TARGET})
# The application icon: its one source is art/chrono-text.svg (G-51)
# The languages' names and extensions, the reference program's file unchanged (decision 19)
qt_add_resources(chrono_text_core "languages" PREFIX "/data" BASE data FILES data/langs.xml data/more_langs.xml)
# The colors of the interface that only Chrono Text has, for a dark and a light UI theme
qt_add_resources(chrono_text_core "ui_themes" PREFIX "/ui-themes" BASE src/ui-themes FILES src/ui-themes/ui-theme-dark.json src/ui-themes/ui-theme-light.json
                 src/ui-themes/ui-theme-high-contrast-dark.json src/ui-themes/ui-theme-high-contrast-light.json)
# The themes with layers: the root theme for dark and for light themes, the shipped themes, and the table of every part they can color
file(GLOB CHRONO_TEXT_LAYERED_THEMES CONFIGURE_DEPENDS data/root-themes/*.json data/editor-themes/*.json)
qt_add_resources(chrono_text_core "layered_themes" PREFIX "/data" BASE data FILES data/editor-theme-parts.json ${CHRONO_TEXT_LAYERED_THEMES})
# The names of the colors of VS Code for each color of the text area
qt_add_resources(chrono_text_core "vs_code_colors" PREFIX "/data" BASE data FILES data/vs-code-colors.json)
# The functions and words of the languages for Auto-Completion, the reference program's files unchanged
file(GLOB CHRONO_TEXT_COMPLETION CONFIGURE_DEPENDS data/autoCompletion/*.xml)
qt_add_resources(chrono_text_core "auto_completion" PREFIX "/data" BASE data FILES ${CHRONO_TEXT_COMPLETION})
# How the functions of a language are found for Function List, the reference program's files unchanged
file(GLOB CHRONO_TEXT_FUNCTIONS CONFIGURE_DEPENDS data/functionList/*.xml)
qt_add_resources(chrono_text_core "function_list" PREFIX "/data" BASE data FILES ${CHRONO_TEXT_FUNCTIONS})
# The texts of the Theme Editor on which the user clicks, our own
file(GLOB CHRONO_TEXT_SAMPLES CONFIGURE_DEPENDS data/samples/*.txt)
qt_add_resources(chrono_text_core "samples" PREFIX "/data" BASE data FILES ${CHRONO_TEXT_SAMPLES})
qt_add_resources(chrono_text_core "icon" PREFIX "/" BASE art FILES art/chrono-text.svg)
# The drawings of the toolbar, one for each button in three styles
file(GLOB CHRONO_TEXT_TOOLBAR CONFIGURE_DEPENDS art/toolbar/*/*.svg)
qt_add_resources(chrono_text_core "toolbar" PREFIX "/art" BASE art FILES ${CHRONO_TEXT_TOOLBAR})
# The program's own icons in both themes (cpp-application-requirements.md, section 9.4), and its fonts (section 14)
file(GLOB CHRONO_TEXT_THEME_ICONS CONFIGURE_DEPENDS art/icons-dark/*.svg art/icons-light/*.svg)
qt_add_resources(chrono_text_core "theme_icons" PREFIX "/art" BASE art FILES ${CHRONO_TEXT_THEME_ICONS})
qt_add_resources(chrono_text_core "fonts" PREFIX "/fonts" BASE fonts
    FILES fonts/cascadia/CascadiaCode-Regular.ttf fonts/cascadia/CascadiaCode-Bold.ttf fonts/cascadia/CascadiaCode-Italic.ttf fonts/cascadia/CascadiaCode-BoldItalic.ttf
    fonts/cascadia/CascadiaMono-Regular.ttf fonts/cascadia/CascadiaMono-Bold.ttf fonts/cascadia/CascadiaMono-Italic.ttf fonts/cascadia/CascadiaMono-BoldItalic.ttf
    fonts/source-code-pro/SourceCodePro-Regular.ttf fonts/source-code-pro/SourceCodePro-Bold.ttf fonts/source-code-pro/SourceCodePro-It.ttf fonts/source-code-pro/SourceCodePro-BoldIt.ttf
    fonts/roboto-mono/RobotoMono-Regular.ttf fonts/roboto-mono/RobotoMono-Bold.ttf fonts/roboto-mono/RobotoMono-Italic.ttf fonts/roboto-mono/RobotoMono-BoldItalic.ttf)
# The translations inside the library, so the program and the tests run with the same US English plural forms
chrono_text_add_translations(chrono_text_core)

add_executable(chrono-text src/main.cpp)
target_compile_options(chrono-text PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(chrono-text PRIVATE chrono_text_core)
# The release build installs the program at the top of the program folder; its libraries go to lib/
set_target_properties(chrono-text PROPERTIES INSTALL_RPATH "$ORIGIN/lib" WIN32_EXECUTABLE ON)  # on Windows without a console beside it
install(TARGETS chrono-text RUNTIME DESTINATION .)
# The Japanese font (Noto Sans JP, OFL): files beside the program in fonts/, used only on a computer without a Japanese
# font. Files, not resources: 9 MB the program reads only when it needs them.
set(CHRONO_TEXT_JAPANESE_FONTS "${PROJECT_SOURCE_DIR}/fonts/NotoSansJP-Regular.otf" "${PROJECT_SOURCE_DIR}/fonts/NotoSansJP-Bold.otf")
add_custom_command(TARGET chrono-text POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:chrono-text>/fonts"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CHRONO_TEXT_JAPANESE_FONTS} "$<TARGET_FILE_DIR:chrono-text>/fonts" VERBATIM)
install(FILES ${CHRONO_TEXT_JAPANESE_FONTS} DESTINATION fonts)
# The files with shortcuts for Import... in Keyboard Shortcuts, beside the program in keyboard-shortcuts/. One has the name of the reference program, which
# stands in one source file only.
set(CHRONO_TEXT_NAME_FILE "${PROJECT_SOURCE_DIR}/src/import_export/reference_program.h")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CHRONO_TEXT_NAME_FILE}")
file(STRINGS "${CHRONO_TEXT_NAME_FILE}" CHRONO_TEXT_REFERENCE_NAME REGEX "QString name = ")
string(REGEX REPLACE "^.*\"(.+)\".*$" "\\1" CHRONO_TEXT_REFERENCE_NAME "${CHRONO_TEXT_REFERENCE_NAME}")
file(REMOVE_RECURSE "${CMAKE_BINARY_DIR}/keyboard-shortcuts")  # no file of an earlier version stays
configure_file(data/keyboard-shortcuts/chrono-text.json "${CMAKE_BINARY_DIR}/keyboard-shortcuts/Chrono Text.json" COPYONLY)
configure_file(data/keyboard-shortcuts/vs-code.json "${CMAKE_BINARY_DIR}/keyboard-shortcuts/VS Code.json" COPYONLY)
configure_file(data/keyboard-shortcuts/reference-program.xml "${CMAKE_BINARY_DIR}/keyboard-shortcuts/${CHRONO_TEXT_REFERENCE_NAME}.xml" COPYONLY)
install(DIRECTORY "${CMAKE_BINARY_DIR}/keyboard-shortcuts" DESTINATION .)
if(WIN32)
    include(cmake/windows_program.cmake)
    chrono_text_make_windows_program(chrono-text)
endif()

if(NOT CHRONO_TEXT_BUILD_TESTS)
    return()
endif()
enable_testing()
add_executable(test_main_window tests/test_main_window.cpp)
target_compile_options(test_main_window PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_main_window PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_main_window COMMAND test_main_window)
set_tests_properties(test_main_window PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_language tests/test_language.cpp)
target_compile_options(test_language PRIVATE ${CHRONO_TEXT_WARNINGS})
target_compile_definitions(test_language PRIVATE CHRONO_TEXT_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
target_link_libraries(test_language PRIVATE chrono_text_core Qt6::Test)
# The test's own small translation, compiled from tests/data/test_language_de.ts
add_custom_command(
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/test-i18n/test_language_de.qm"
    COMMAND Qt6::lconvert -i "${PROJECT_SOURCE_DIR}/tests/data/test_language_de.ts"
            -o "${CMAKE_CURRENT_BINARY_DIR}/test-i18n/test_language_de.qm" -of qm
    DEPENDS "${PROJECT_SOURCE_DIR}/tests/data/test_language_de.ts"
    VERBATIM
)
qt_add_resources(test_language "test_translations" PREFIX "/test-i18n" BASE "${CMAKE_CURRENT_BINARY_DIR}/test-i18n"
    FILES "${CMAKE_CURRENT_BINARY_DIR}/test-i18n/test_language_de.qm")
add_test(NAME test_language COMMAND test_language)
set_tests_properties(test_language PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_appearance tests/test_appearance.cpp)
target_compile_options(test_appearance PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_appearance PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_appearance COMMAND test_appearance)
# An offscreen screen of 1920 x 1080, so large scales are not clamped (cpp-application-requirements.md, 10.8 trap 19)
set_tests_properties(test_appearance PROPERTIES TIMEOUT 20
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen:size=1920x1080")

add_executable(test_window_place tests/test_window_place.cpp)
target_compile_options(test_window_place PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_window_place PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_window_place COMMAND test_window_place)
set_tests_properties(test_window_place PROPERTIES TIMEOUT 20
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen:size=1920x1080")

add_executable(test_documents tests/test_documents.cpp)
target_compile_options(test_documents PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_documents PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_documents COMMAND test_documents)
set_tests_properties(test_documents PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_encodings tests/test_encodings.cpp)
target_compile_options(test_encodings PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_encodings PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_encodings COMMAND test_encodings)
set_tests_properties(test_encodings PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_status_bar tests/test_status_bar.cpp)
target_compile_options(test_status_bar PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_status_bar PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_status_bar COMMAND test_status_bar)
set_tests_properties(test_status_bar PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_user_languages tests/test_user_languages.cpp)
target_compile_options(test_user_languages PRIVATE ${CHRONO_TEXT_WARNINGS})
target_compile_definitions(test_user_languages PRIVATE CHRONO_TEXT_USER_LANGUAGES="${CMAKE_CURRENT_SOURCE_DIR}/tests/data/user-languages")
target_link_libraries(test_user_languages PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_user_languages COMMAND test_user_languages)
set_tests_properties(test_user_languages PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
# Prints how the program colors and folds a text in a language of the user; no test of its own.
add_executable(compare_lines tests/compare_lines.cpp)
target_compile_options(compare_lines PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(compare_lines PRIVATE chrono_text_core)

add_executable(language_styles tests/language_styles.cpp)
target_compile_options(language_styles PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(language_styles PRIVATE chrono_text_core)

add_executable(test_languages tests/test_languages.cpp)
target_compile_options(test_languages PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_languages PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_languages COMMAND test_languages)
set_tests_properties(test_languages PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_text_theme tests/test_text_theme.cpp)
target_compile_options(test_text_theme PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_text_theme PRIVATE chrono_text_core Qt6::Test)
# A file of name patterns the shipped data may not hold (outside the format's root element), given when configuring;
# without it that test is skipped.
set(CHRONO_TEXT_NAME_PATTERNS "" CACHE FILEPATH "Patterns the shipped data files may not hold")
target_compile_definitions(test_text_theme PRIVATE CHRONO_TEXT_DATA="${CMAKE_CURRENT_SOURCE_DIR}/data"
    CHRONO_TEXT_NAME_PATTERNS="${CHRONO_TEXT_NAME_PATTERNS}")
add_test(NAME test_text_theme COMMAND test_text_theme)
set_tests_properties(test_text_theme PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_layered_themes tests/test_layered_themes.cpp)
target_compile_options(test_layered_themes PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_layered_themes PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_layered_themes COMMAND test_layered_themes)
set_tests_properties(test_layered_themes PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable(test_older_themes tests/test_older_themes.cpp)
target_compile_options(test_older_themes PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_older_themes PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_older_themes COMMAND test_older_themes)
set_tests_properties(test_older_themes PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_theme_json tests/test_theme_json.cpp)
target_compile_options(test_theme_json PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_theme_json PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_theme_json COMMAND test_theme_json)
set_tests_properties(test_theme_json PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_text_styler tests/test_text_styler.cpp)
target_compile_options(test_text_styler PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_text_styler PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_text_styler COMMAND test_text_styler)
set_tests_properties(test_text_styler PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_escape_sequences tests/test_escape_sequences.cpp)
target_compile_options(test_escape_sequences PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_escape_sequences PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_escape_sequences COMMAND test_escape_sequences)
set_tests_properties(test_escape_sequences PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_column_editing tests/test_column_editing.cpp)
target_compile_options(test_column_editing PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_column_editing PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_column_editing COMMAND test_column_editing)
set_tests_properties(test_column_editing PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_column_numbers tests/test_column_numbers.cpp)
target_compile_options(test_column_numbers PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_column_numbers PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_column_numbers COMMAND test_column_numbers)
set_tests_properties(test_column_numbers PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_column_editor tests/test_column_editor.cpp)
target_compile_options(test_column_editor PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_column_editor PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_column_editor COMMAND test_column_editor)
set_tests_properties(test_column_editor PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")


add_executable(test_settings_export tests/test_settings_export.cpp)
target_compile_options(test_settings_export PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_settings_export PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_settings_export COMMAND test_settings_export)
set_tests_properties(test_settings_export PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_settings_general tests/test_settings_general.cpp)
target_compile_options(test_settings_general PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_settings_general PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_settings_general COMMAND test_settings_general)
set_tests_properties(test_settings_general PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_keyboard_shortcuts tests/test_keyboard_shortcuts.cpp)
target_compile_options(test_keyboard_shortcuts PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_keyboard_shortcuts PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_keyboard_shortcuts COMMAND test_keyboard_shortcuts)
set_tests_properties(test_keyboard_shortcuts PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable(test_shift_and_signs tests/test_shift_and_signs.cpp)
target_compile_options(test_shift_and_signs PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_shift_and_signs PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_shift_and_signs COMMAND test_shift_and_signs)
set_tests_properties(test_shift_and_signs PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable(test_key_pairs tests/test_key_pairs.cpp)
target_compile_options(test_key_pairs PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_key_pairs PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_key_pairs COMMAND test_key_pairs)
set_tests_properties(test_key_pairs PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_macros tests/test_macros.cpp)
target_compile_options(test_macros PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_macros PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_macros COMMAND test_macros)
set_tests_properties(test_macros PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_edit_macros tests/test_edit_macros.cpp)
target_compile_options(test_edit_macros PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_edit_macros PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_edit_macros COMMAND test_edit_macros)
set_tests_properties(test_edit_macros PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_macro_runs tests/test_macro_runs.cpp)
target_compile_options(test_macro_runs PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_macro_runs PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_macro_runs COMMAND test_macro_runs)
set_tests_properties(test_macro_runs PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_settings_appearance tests/test_settings_appearance.cpp)
target_compile_options(test_settings_appearance PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_settings_appearance PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_settings_appearance COMMAND test_settings_appearance)
set_tests_properties(test_settings_appearance PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable(test_editing_rules tests/test_editing_rules.cpp)
target_compile_options(test_editing_rules PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_editing_rules PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_editing_rules COMMAND test_editing_rules)
set_tests_properties(test_editing_rules PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable(test_settings_editing tests/test_settings_editing.cpp)
target_compile_options(test_settings_editing PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_settings_editing PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_settings_editing COMMAND test_settings_editing)
set_tests_properties(test_settings_editing PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")


add_executable(test_settings_search tests/test_settings_search.cpp)
target_compile_options(test_settings_search PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_settings_search PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_settings_search COMMAND test_settings_search)
set_tests_properties(test_settings_search PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_settings_keys tests/test_settings_keys.cpp)
target_compile_options(test_settings_keys PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_settings_keys PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_settings_keys COMMAND test_settings_keys)
set_tests_properties(test_settings_keys PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_menu_keys tests/test_menu_keys.cpp)
target_compile_options(test_menu_keys PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_menu_keys PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_menu_keys COMMAND test_menu_keys)
set_tests_properties(test_menu_keys PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# Its own platform theme stands in for a desktop with its own fonts: that needs Qt's platform headers.
find_package(Qt6 REQUIRED COMPONENTS GuiPrivate)
add_executable(test_desktop_fonts tests/test_desktop_fonts.cpp)
target_compile_options(test_desktop_fonts PRIVATE ${CHRONO_TEXT_WARNINGS})
target_compile_definitions(test_desktop_fonts PRIVATE QT_STATICPLUGIN)
target_link_libraries(test_desktop_fonts PRIVATE chrono_text_core Qt6::GuiPrivate Qt6::Test)
add_test(NAME test_desktop_fonts COMMAND test_desktop_fonts)
set_tests_properties(test_desktop_fonts PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QPA_PLATFORMTHEME=testdesktop")

add_executable(test_eol_conversion tests/test_eol_conversion.cpp)
target_compile_options(test_eol_conversion PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_eol_conversion PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_eol_conversion COMMAND test_eol_conversion)
set_tests_properties(test_eol_conversion PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_text_search tests/test_text_search.cpp)
target_compile_options(test_text_search PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_text_search PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_text_search COMMAND test_text_search)
set_tests_properties(test_text_search PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_find_window tests/test_find_window.cpp)
target_compile_options(test_find_window PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_find_window PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_find_window COMMAND test_find_window)
set_tests_properties(test_find_window PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_search_menu tests/test_search_menu.cpp)
target_compile_options(test_search_menu PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_search_menu PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_search_menu COMMAND test_search_menu)
set_tests_properties(test_search_menu PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_bookmarks tests/test_bookmarks.cpp)
target_compile_options(test_bookmarks PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_bookmarks PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_bookmarks COMMAND test_bookmarks)
set_tests_properties(test_bookmarks PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_edit_menu tests/test_edit_menu.cpp)
target_compile_options(test_edit_menu PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_edit_menu PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_edit_menu COMMAND test_edit_menu)
set_tests_properties(test_edit_menu PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_document_commands tests/test_document_commands.cpp)
target_compile_options(test_document_commands PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_document_commands PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_document_commands COMMAND test_document_commands)
set_tests_properties(test_document_commands PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_multi_select_and_indent tests/test_multi_select_and_indent.cpp)
target_compile_options(test_multi_select_and_indent PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_multi_select_and_indent PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_multi_select_and_indent COMMAND test_multi_select_and_indent)
set_tests_properties(test_multi_select_and_indent PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_character_and_clipboard_panels tests/test_character_and_clipboard_panels.cpp)
target_compile_options(test_character_and_clipboard_panels PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_character_and_clipboard_panels PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_character_and_clipboard_panels COMMAND test_character_and_clipboard_panels)
set_tests_properties(test_character_and_clipboard_panels PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_auto_completion tests/test_auto_completion.cpp)
target_compile_options(test_auto_completion PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_auto_completion PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_auto_completion COMMAND test_auto_completion)
set_tests_properties(test_auto_completion PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_view_text tests/test_view_text.cpp)
target_compile_options(test_view_text PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_view_text PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_view_text COMMAND test_view_text)
set_tests_properties(test_view_text PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_view_window tests/test_view_window.cpp)
target_compile_options(test_view_window PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_view_window PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_view_window COMMAND test_view_window)
set_tests_properties(test_view_window PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_tabs tests/test_tabs.cpp)
target_compile_options(test_tabs PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_tabs PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_tabs COMMAND test_tabs)
set_tests_properties(test_tabs PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable(test_tab_areas tests/test_tab_areas.cpp)
target_compile_options(test_tab_areas PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_tab_areas PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_tab_areas COMMAND test_tab_areas)
set_tests_properties(test_tab_areas PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable(test_vs_code_shortcuts tests/test_vs_code_shortcuts.cpp)
target_compile_options(test_vs_code_shortcuts PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_vs_code_shortcuts PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_vs_code_shortcuts COMMAND test_vs_code_shortcuts)
set_tests_properties(test_vs_code_shortcuts PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable(test_shortcut_sets tests/test_shortcut_sets.cpp)
target_compile_options(test_shortcut_sets PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_shortcut_sets PRIVATE chrono_text_core Qt6::Test)
target_compile_definitions(test_shortcut_sets PRIVATE TEST_DATA="${CMAKE_SOURCE_DIR}/tests/data")
add_test(NAME test_shortcut_sets COMMAND test_shortcut_sets)
set_tests_properties(test_shortcut_sets PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_import_export tests/test_import_export.cpp)
target_compile_options(test_import_export PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_import_export PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_import_export COMMAND test_import_export)
set_tests_properties(test_import_export PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
target_compile_definitions(test_import_export PRIVATE TEST_FOLDER="${CMAKE_SOURCE_DIR}/tests")
add_executable(test_shortcuts_window tests/test_shortcuts_window.cpp)
target_compile_options(test_shortcuts_window PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_shortcuts_window PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_shortcuts_window COMMAND test_shortcuts_window)
set_tests_properties(test_shortcuts_window PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable(test_brackets tests/test_brackets.cpp)
target_compile_options(test_brackets PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_brackets PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_brackets COMMAND test_brackets)
set_tests_properties(test_brackets PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable(test_mark tests/test_mark.cpp)
target_compile_options(test_mark PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_mark PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_mark COMMAND test_mark)
set_tests_properties(test_mark PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable(test_settings_pages tests/test_settings_pages.cpp)
target_compile_options(test_settings_pages PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_settings_pages PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_settings_pages COMMAND test_settings_pages)
set_tests_properties(test_settings_pages PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen:configfile=${CMAKE_SOURCE_DIR}/tests/data/screen_1920x1080.json")
add_executable(test_smallest_window tests/test_smallest_window.cpp)
target_compile_options(test_smallest_window PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_smallest_window PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_smallest_window COMMAND test_smallest_window)
set_tests_properties(test_smallest_window PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen:configfile=${CMAKE_SOURCE_DIR}/tests/data/screen_1920x1080.json")
if(NOT WIN32)  # the kinds of files as the desktops of Linux have them
    add_executable(test_desktop_file_types tests/test_desktop_file_types.cpp)
    target_compile_options(test_desktop_file_types PRIVATE ${CHRONO_TEXT_WARNINGS})
    target_compile_definitions(test_desktop_file_types PRIVATE LAUNCHER_PATH="${CMAKE_SOURCE_DIR}/packaging/chrono-text.desktop" OUR_KINDS="${CMAKE_SOURCE_DIR}/packaging/chrono-text-file-types.xml")
    target_link_libraries(test_desktop_file_types PRIVATE chrono_text_core Qt6::Test)
    add_test(NAME test_desktop_file_types COMMAND test_desktop_file_types)
    set_tests_properties(test_desktop_file_types PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
add_executable(test_list_room tests/test_list_room.cpp)
target_compile_options(test_list_room PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_list_room PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_list_room COMMAND test_list_room)
# A screen of 2560 x 1440, so the windows fit at 200% and are not bounded by it
set_tests_properties(test_list_room PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen:configfile=${CMAKE_SOURCE_DIR}/tests/data/screen_2560x1440.json")
if(NOT WIN32)  # the lists of file types as the desktops of Linux have them
    add_executable(test_file_types tests/test_file_types.cpp)
    target_compile_options(test_file_types PRIVATE ${CHRONO_TEXT_WARNINGS})
    target_compile_definitions(test_file_types PRIVATE OUR_KINDS="${CMAKE_SOURCE_DIR}/packaging/chrono-text-file-types.xml")
    target_link_libraries(test_file_types PRIVATE chrono_text_core Qt6::Test)
    add_test(NAME test_file_types COMMAND test_file_types)
    set_tests_properties(test_file_types PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
add_executable(test_settings_folder tests/test_settings_folder.cpp)
target_compile_options(test_settings_folder PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_settings_folder PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_settings_folder COMMAND test_settings_folder)
set_tests_properties(test_settings_folder PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable(test_file_drops tests/test_file_drops.cpp)
target_compile_options(test_file_drops PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_file_drops PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_file_drops COMMAND test_file_drops)
set_tests_properties(test_file_drops PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable(test_large_files tests/test_large_files.cpp)
target_compile_options(test_large_files PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_large_files PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_large_files COMMAND test_large_files)
set_tests_properties(test_large_files PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable(test_backup tests/test_backup.cpp)
target_compile_options(test_backup PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_backup PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_backup COMMAND test_backup)
set_tests_properties(test_backup PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable(test_printing tests/test_printing.cpp)
target_compile_options(test_printing PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_printing PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_printing COMMAND test_printing)
set_tests_properties(test_printing PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable(test_sessions tests/test_sessions.cpp)
target_compile_options(test_sessions PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_sessions PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_sessions COMMAND test_sessions)
set_tests_properties(test_sessions PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable(test_files_on_disk tests/test_files_on_disk.cpp)
target_compile_options(test_files_on_disk PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_files_on_disk PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_files_on_disk COMMAND test_files_on_disk)
set_tests_properties(test_files_on_disk PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable(test_panels_open_again tests/test_panels_open_again.cpp)
target_compile_options(test_panels_open_again PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_panels_open_again PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_panels_open_again COMMAND test_panels_open_again)
set_tests_properties(test_panels_open_again PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable(test_menu_bar tests/test_menu_bar.cpp)
target_compile_options(test_menu_bar PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_menu_bar PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_menu_bar COMMAND test_menu_bar)
set_tests_properties(test_menu_bar PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable(test_text_command_keys tests/test_text_command_keys.cpp)
target_compile_options(test_text_command_keys PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_text_command_keys PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_text_command_keys COMMAND test_text_command_keys)
set_tests_properties(test_text_command_keys PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable(test_toolbar tests/test_toolbar.cpp)
target_compile_options(test_toolbar PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_toolbar PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_toolbar COMMAND test_toolbar)
set_tests_properties(test_toolbar PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable(test_function_list tests/test_function_list.cpp)
target_compile_options(test_function_list PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_function_list PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_function_list COMMAND test_function_list)
set_tests_properties(test_function_list PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable(test_function_definitions tests/test_function_definitions.cpp)
target_compile_options(test_function_definitions PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_function_definitions PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_function_definitions COMMAND test_function_definitions)
set_tests_properties(test_function_definitions PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable(test_workspace tests/test_workspace.cpp)
target_compile_options(test_workspace PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_workspace PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_workspace COMMAND test_workspace)
set_tests_properties(test_workspace PROPERTIES TIMEOUT 40 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable(test_document_list tests/test_document_list.cpp)
target_compile_options(test_document_list PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_document_list PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_document_list COMMAND test_document_list)
set_tests_properties(test_document_list PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable(test_compare tests/test_compare.cpp)
target_compile_options(test_compare PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_compare PRIVATE chrono_text_core Qt6::Test)
target_compile_definitions(test_compare PRIVATE CHRONO_TEXT_TEST_DATA="${CMAKE_SOURCE_DIR}/tests/data")
add_test(NAME test_compare COMMAND test_compare)
set_tests_properties(test_compare PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable(test_compare_repositories tests/test_compare_repositories.cpp)
target_compile_options(test_compare_repositories PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_compare_repositories PRIVATE chrono_text_core Qt6::Test)
target_link_libraries(test_compare_repositories PRIVATE Qt6::Sql)
add_test(NAME test_compare_repositories COMMAND test_compare_repositories)
set_tests_properties(test_compare_repositories PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable(test_compare_view tests/test_compare_view.cpp)
target_compile_options(test_compare_view PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_compare_view PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_compare_view COMMAND test_compare_view)
set_tests_properties(test_compare_view PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable(test_document_map tests/test_document_map.cpp)
target_compile_options(test_document_map PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_document_map PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_document_map COMMAND test_document_map)
set_tests_properties(test_document_map PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

if(NOT WIN32)  # permissions, owners and access rules as Linux has them
    add_executable(test_file_attributes tests/test_file_attributes.cpp)
    target_compile_options(test_file_attributes PRIVATE ${CHRONO_TEXT_WARNINGS})
    target_link_libraries(test_file_attributes PRIVATE chrono_text_core Qt6::Test)
    add_test(NAME test_file_attributes COMMAND test_file_attributes)
    set_tests_properties(test_file_attributes PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

add_executable(test_highlights tests/test_highlights.cpp)
target_compile_options(test_highlights PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_highlights PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_highlights COMMAND test_highlights)
set_tests_properties(test_highlights PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_search_results tests/test_search_results.cpp)
target_compile_options(test_search_results PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_search_results PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_search_results COMMAND test_search_results)
set_tests_properties(test_search_results PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_find_in_files tests/test_find_in_files.cpp)
target_compile_options(test_find_in_files PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_find_in_files PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_find_in_files COMMAND test_find_in_files)
set_tests_properties(test_find_in_files PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_replace_in_files tests/test_replace_in_files.cpp)
target_compile_options(test_replace_in_files PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_replace_in_files PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_replace_in_files COMMAND test_replace_in_files)
set_tests_properties(test_replace_in_files PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(test_text_place tests/test_text_place.cpp)
target_compile_options(test_text_place PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_text_place PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_text_place COMMAND test_text_place)
set_tests_properties(test_text_place PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen:size=1920x1080")

add_executable(test_popup_placement tests/test_popup_placement.cpp)
target_compile_options(test_popup_placement PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_popup_placement PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_popup_placement COMMAND test_popup_placement)
set_tests_properties(test_popup_placement PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen:configfile=${CMAKE_SOURCE_DIR}/tests/data/screen_1920x1080.json")

add_executable(test_replace tests/test_replace.cpp)
target_compile_options(test_replace PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_replace PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_replace COMMAND test_replace)
set_tests_properties(test_replace PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen:size=1920x1080")

add_executable(test_regular_expressions tests/test_regular_expressions.cpp)
target_compile_options(test_regular_expressions PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_regular_expressions PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_regular_expressions COMMAND test_regular_expressions)
set_tests_properties(test_regular_expressions PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen:size=1920x1080")

add_executable(test_custom_texts tests/test_custom_texts.cpp)
target_compile_options(test_custom_texts PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_custom_texts PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_custom_texts COMMAND test_custom_texts)
set_tests_properties(test_custom_texts PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen:size=1920x1080")

add_executable(test_settings_of_window tests/test_settings_of_window.cpp)
target_compile_options(test_settings_of_window PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_settings_of_window PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_settings_of_window COMMAND test_settings_of_window)
set_tests_properties(test_settings_of_window PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen:size=1920x1080")

# No icon of a test ever reaches the desktop's system tray.
add_executable(test_system_tray tests/test_system_tray.cpp)
target_compile_options(test_system_tray PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_system_tray PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_system_tray COMMAND test_system_tray)
set_tests_properties(test_system_tray PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen:size=1920x1080;DBUS_SESSION_BUS_ADDRESS=unix:path=/nonexistent")

add_executable(test_more_instances tests/test_more_instances.cpp)
target_compile_options(test_more_instances PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_more_instances PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_more_instances COMMAND test_more_instances)
set_tests_properties(test_more_instances PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen:size=1920x1080;DBUS_SESSION_BUS_ADDRESS=unix:path=/nonexistent")

add_executable(test_tabs_between_instances tests/test_tabs_between_instances.cpp)
target_compile_options(test_tabs_between_instances PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_tabs_between_instances PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_tabs_between_instances COMMAND test_tabs_between_instances)
set_tests_properties(test_tabs_between_instances PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen:size=1920x1080;DBUS_SESSION_BUS_ADDRESS=unix:path=/nonexistent")

add_executable(test_settings_of_files tests/test_settings_of_files.cpp)
target_compile_options(test_settings_of_files PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_settings_of_files PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_settings_of_files COMMAND test_settings_of_files)
set_tests_properties(test_settings_of_files PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen:size=1920x1080")

add_executable(test_settings_of_languages tests/test_settings_of_languages.cpp)
target_compile_options(test_settings_of_languages PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_settings_of_languages PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_settings_of_languages COMMAND test_settings_of_languages)
set_tests_properties(test_settings_of_languages PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen:size=1920x1080")

add_executable(test_settings_at_work tests/test_settings_at_work.cpp)
target_compile_options(test_settings_at_work PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_settings_at_work PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_settings_at_work COMMAND test_settings_at_work)
set_tests_properties(test_settings_at_work PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen:size=1920x1080")

add_executable(test_theme_editor tests/test_theme_editor.cpp tests/theme_editor_fixture.cpp)
target_compile_options(test_theme_editor PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_theme_editor PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_theme_editor COMMAND test_theme_editor)
set_tests_properties(test_theme_editor PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen:size=1920x1080")
add_executable(test_text_font tests/test_text_font.cpp tests/theme_editor_fixture.cpp)
target_compile_options(test_text_font PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_text_font PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_text_font COMMAND test_text_font)
set_tests_properties(test_text_font PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen:size=1920x1080")
add_executable(test_vs_code_themes tests/test_vs_code_themes.cpp tests/theme_editor_fixture.cpp)
target_compile_options(test_vs_code_themes PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_vs_code_themes PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_vs_code_themes COMMAND test_vs_code_themes)
set_tests_properties(test_vs_code_themes PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen:size=1920x1080")
add_executable(test_installed_fonts tests/test_installed_fonts.cpp tests/theme_editor_fixture.cpp)
target_compile_options(test_installed_fonts PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_installed_fonts PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_installed_fonts COMMAND test_installed_fonts)
set_tests_properties(test_installed_fonts PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen:size=1920x1080")
add_executable(test_dialog_boxes tests/test_dialog_boxes.cpp tests/theme_editor_fixture.cpp)
target_compile_options(test_dialog_boxes PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_dialog_boxes PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_dialog_boxes COMMAND test_dialog_boxes)
set_tests_properties(test_dialog_boxes PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen:size=1920x1080")

add_executable(test_kept_window_places tests/test_kept_window_places.cpp tests/theme_editor_fixture.cpp)
target_compile_options(test_kept_window_places PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_kept_window_places PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_kept_window_places COMMAND test_kept_window_places)
set_tests_properties(test_kept_window_places PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen:configfile=${CMAKE_SOURCE_DIR}/tests/data/screen_1920x1080.json")

add_executable(test_translations tests/test_translations.cpp tests/theme_editor_fixture.cpp)
target_compile_definitions(test_translations PRIVATE CHRONO_TEXT_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
target_compile_options(test_translations PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_translations PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_translations COMMAND test_translations)
set_tests_properties(test_translations PROPERTIES TIMEOUT 60 ENVIRONMENT "QT_QPA_PLATFORM=offscreen:size=1920x1080")

add_executable(test_colors_in_code tests/test_colors_in_code.cpp)
target_include_directories(test_colors_in_code PRIVATE ${chrono_cpp_library_SOURCE_DIR}/tests)
target_compile_definitions(test_colors_in_code PRIVATE SOURCE_FOLDER="${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_options(test_colors_in_code PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_colors_in_code PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_colors_in_code COMMAND test_colors_in_code)
set_tests_properties(test_colors_in_code PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen:size=1920x1080")

# The windows on top under a real KWin on a closed screen of its own, on X11 and on Wayland, with the tools of the library; skipped
# where KWin isn't installed.
if(UNIX AND NOT APPLE)
    find_package(Qt6 REQUIRED COMPONENTS DBus)
    set(library_tests ${chrono_cpp_library_SOURCE_DIR}/tests)
    add_executable(test_title_bars tests/test_title_bars.cpp tests/theme_editor_fixture.cpp ${library_tests}/window_manager.cpp ${library_tests}/window_manager.h)
    target_include_directories(test_title_bars PRIVATE ${library_tests})
    target_compile_options(test_title_bars PRIVATE ${CHRONO_TEXT_WARNINGS})
    target_link_libraries(test_title_bars PRIVATE chrono_text_core Qt6::Test Qt6::DBus)
    foreach(kind x11 wayland)
        add_test(NAME test_title_bars_${kind} COMMAND ${library_tests}/under_kwin.sh ${kind} $<TARGET_FILE:test_title_bars>)
        set_tests_properties(test_title_bars_${kind} PROPERTIES TIMEOUT 60 SKIP_RETURN_CODE 77)
        add_test(NAME test_kept_window_places_${kind} COMMAND ${library_tests}/under_kwin.sh ${kind} $<TARGET_FILE:test_kept_window_places>)
        set_tests_properties(test_kept_window_places_${kind} PROPERTIES TIMEOUT 60 SKIP_RETURN_CODE 77)
    endforeach()
    add_executable(test_place_after_modes tests/test_place_after_modes.cpp)
    target_compile_options(test_place_after_modes PRIVATE ${CHRONO_TEXT_WARNINGS})
    target_link_libraries(test_place_after_modes PRIVATE chrono_text_core Qt6::Test)
    add_test(NAME test_place_after_modes_x11 COMMAND ${library_tests}/under_kwin.sh x11 $<TARGET_FILE:test_place_after_modes>)
    set_tests_properties(test_place_after_modes_x11 PROPERTIES TIMEOUT 60 SKIP_RETURN_CODE 77)
    add_test(NAME test_shift_and_signs_x11 COMMAND ${library_tests}/under_kwin.sh x11 $<TARGET_FILE:test_shift_and_signs>)
    set_tests_properties(test_shift_and_signs_x11 PROPERTIES TIMEOUT 60 SKIP_RETURN_CODE 77)
endif()
add_executable(test_language_editor tests/test_language_editor.cpp tests/theme_editor_fixture.cpp)
target_compile_options(test_language_editor PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_language_editor PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_language_editor COMMAND test_language_editor)
set_tests_properties(test_language_editor PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen:configfile=${CMAKE_SOURCE_DIR}/tests/data/screen_1920x1080.json")

add_executable(test_theme_editor_parts tests/test_theme_editor_parts.cpp tests/theme_editor_fixture.cpp)
target_compile_options(test_theme_editor_parts PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_theme_editor_parts PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_theme_editor_parts COMMAND test_theme_editor_parts)
# It looks at every part of every language, about 17 seconds: a limit of its own.
set_tests_properties(test_theme_editor_parts PROPERTIES TIMEOUT 60 ENVIRONMENT "QT_QPA_PLATFORM=offscreen:configfile=${CMAKE_SOURCE_DIR}/tests/data/screen_1920x1080.json")
# The theme files of before version 1.2.155, with which these tests compare
foreach(test test_text_theme test_layered_themes test_older_themes test_text_styler test_theme_editor test_text_font test_theme_editor_parts)
    target_compile_definitions(${test} PRIVATE CHRONO_TEXT_OLD_THEMES="${CMAKE_CURRENT_SOURCE_DIR}/tests/data/xml-editor-themes")
endforeach()

add_executable(test_switched_off_colors tests/test_switched_off_colors.cpp)
target_compile_options(test_switched_off_colors PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_switched_off_colors PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_switched_off_colors COMMAND test_switched_off_colors)
set_tests_properties(test_switched_off_colors PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen:size=1920x1080")

add_executable(test_theme_sample tests/test_theme_sample.cpp)
target_compile_options(test_theme_sample PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_theme_sample PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_theme_sample COMMAND test_theme_sample)
set_tests_properties(test_theme_sample PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen:size=1920x1080")

add_executable(test_save_dialog tests/test_save_dialog.cpp)
target_compile_options(test_save_dialog PRIVATE ${CHRONO_TEXT_WARNINGS})
target_link_libraries(test_save_dialog PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_save_dialog COMMAND test_save_dialog)
set_tests_properties(test_save_dialog PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen:size=1920x1080")

if(WIN32)
    # Only made-up extensions and names of its own in the registry
    add_executable(test_file_types_windows tests/test_file_types_windows.cpp)
    target_compile_options(test_file_types_windows PRIVATE ${CHRONO_TEXT_WARNINGS})
    target_link_libraries(test_file_types_windows PRIVATE chrono_text_core Qt6::Test advapi32)
    add_test(NAME test_file_types_windows COMMAND test_file_types_windows)
    set_tests_properties(test_file_types_windows PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen:size=1920x1080")

    add_executable(test_windows tests/test_windows.cpp)
    target_compile_options(test_windows PRIVATE ${CHRONO_TEXT_WARNINGS})
    target_link_libraries(test_windows PRIVATE chrono_text_core Qt6::Test advapi32)
    add_test(NAME test_windows COMMAND test_windows)
    set_tests_properties(test_windows PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    add_executable(test_windows_printing tests/test_windows_printing.cpp)
    target_compile_options(test_windows_printing PRIVATE ${CHRONO_TEXT_WARNINGS})
    target_link_libraries(test_windows_printing PRIVATE chrono_text_core Qt6::Test)
    add_test(NAME test_windows_printing COMMAND test_windows_printing)
    set_tests_properties(test_windows_printing PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

# No test can reach a print server, so nothing of a test ever comes out of a printer.
get_property(all_tests DIRECTORY PROPERTY TESTS)
set_property(TEST ${all_tests} APPEND PROPERTY ENVIRONMENT "CUPS_SERVER=127.0.0.1:1")
if(WIN32)
    file(COPY tests/data/screen_1920x1080.json tests/data/screen_2560x1440.json DESTINATION tests/data)
endif()
# Each test has a folder for settings of its own, so none reads or writes the settings and themes of whoever runs it.
if(NOT WIN32)
    foreach(test ${all_tests})
        file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/test-home/${test}")
        set_property(TEST ${test} APPEND PROPERTY ENVIRONMENT "XDG_CONFIG_HOME=${CMAKE_BINARY_DIR}/test-home/${test}")
    endforeach()
endif()
# On Windows the folders of the user follow from USERPROFILE: each test gets one of its own, so none writes in those of whoever runs it.
if(WIN32)
    foreach(test ${all_tests})
        # The tests type and compare texts with the line endings of Linux; test_windows has those of Windows
        if(NOT test STREQUAL "test_windows")
            target_sources(${test} PRIVATE tests/unix_line_endings.cpp)
        endif()
        # A colon in a file name ends it here, so the file with the screen is named from the build folder; and Qt has no fonts of its own there
        get_property(environment TEST ${test} PROPERTY ENVIRONMENT)
        string(REPLACE "configfile=${CMAKE_SOURCE_DIR}/" "configfile=" environment "${environment}")
        # Making a window takes several times as long there
        get_property(limit TEST ${test} PROPERTY TIMEOUT)
        math(EXPR limit "${limit} * 4")
        set_property(TEST ${test} PROPERTY TIMEOUT ${limit})
        set_property(TEST ${test} PROPERTY ENVIRONMENT "${environment}" "QT_QPA_FONTDIR=$ENV{SystemRoot}/Fonts")
        set(home "${CMAKE_BINARY_DIR}/test-home/${test}")
        file(MAKE_DIRECTORY "${home}/AppData/Local" "${home}/AppData/Roaming" "${home}/Temp")
        set_property(TEST ${test} APPEND PROPERTY ENVIRONMENT "USERPROFILE=${home}" "TMP=${home}/Temp" "TEMP=${home}/Temp")
    endforeach()
endif()
