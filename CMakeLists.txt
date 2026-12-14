cmake_minimum_required(VERSION 3.16)
project(chrono-text VERSION 0.0.3 LANGUAGES CXX)

# --- Version ------------------------------------------------------------
# CMakeLists.txt 0.0.3

# --- Version history ----------------------------------------------------
# v0.0.3: The text area's key table
# v0.0.2: The program, its libraries Scintilla and Lexilla, and its tests
# v0.0.1: Initial release

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Core5Compat Test)

include(cmake/scintilla.cmake)
include(cmake/lexilla.cmake)

# The program's own code, shared by the program and its tests
add_library(chrono_text_core STATIC
    src/application_arguments.cpp
    src/main_window.cpp
    src/menu_builder.cpp
    src/text_area_keys.cpp
    src/menus/file_menu.cpp
    src/menus/edit_menu.cpp
    src/menus/search_menu.cpp
    src/menus/view_menu.cpp
    src/menus/encoding_menu.cpp
)
target_include_directories(chrono_text_core PUBLIC src)
target_compile_definitions(chrono_text_core PUBLIC CHRONO_TEXT_VERSION="${PROJECT_VERSION}")
target_compile_options(chrono_text_core PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(chrono_text_core PUBLIC Qt6::Widgets scintilla_qt lexilla)

add_executable(chrono-text src/main.cpp)
target_compile_options(chrono-text PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(chrono-text PRIVATE chrono_text_core)

enable_testing()
add_executable(test_main_window tests/test_main_window.cpp)
target_compile_options(test_main_window PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(test_main_window PRIVATE chrono_text_core Qt6::Test)
add_test(NAME test_main_window COMMAND test_main_window)
set_tests_properties(test_main_window PROPERTIES TIMEOUT 20 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
