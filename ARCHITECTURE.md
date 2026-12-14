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
7. `art/chrono-text.svg` is the application icon's one source: CMake builds it into the program for the window, and
   the packages install it for the desktop.
8. `packaging/` makes the Linux packages, run by `build.sh`: `builder/` makes a Ubuntu 22.04 builder image with its
   own Qt and builds the program folder in it (the program, Qt's libraries and plugins, `qt.conf`, the licences);
   `nfpm.yaml` turns that folder, the desktop entry, the app description and the icon into a `.deb` and an `.rpm`;
   `extend/package-check.sh` checks an installed package. The CMake switch `CHRONO_TEXT_BUILD_TESTS=OFF` leaves the
   tests out of that build.
