# Architecture of Chrono Text

C++20, Qt 6 Widgets, built with CMake.

1. `src/main.cpp` starts the application; `src/application_arguments.*` gives Qt its arguments, with `-nograb`.
2. `src/main_window.*` is the window: the menu bar and the text area, and what each working menu item does.
3. `src/menu_table.h` holds the format of a menu definition: one line per item, with its level, text, shortcut and
   command. `src/menu_builder.*` turns a definition into a Qt menu, greyed out where an item has no command.
4. `src/menus/` holds one file per menu: File, Edit, Search, View and Encoding.
5. `third_party/scintilla` and `third_party/lexilla` hold the unchanged library sources (`third_party/SOURCES.md`);
   `cmake/scintilla.cmake` builds Scintilla's own Qt widget and `cmake/lexilla.cmake` builds Lexilla.
6. `tests/` holds the Qt Test programs.
