# --- Version ------------------------------------------------------------
# lexilla.cmake 0.0.2

# --- Version history ----------------------------------------------------
# v0.0.2: Initial release: Lexilla, built from the unchanged source in third_party/lexilla

set(LEXILLA_DIR ${CMAKE_SOURCE_DIR}/third_party/lexilla)
file(GLOB LEXILLA_SOURCES ${LEXILLA_DIR}/src/Lexilla.cxx ${LEXILLA_DIR}/lexlib/*.cxx ${LEXILLA_DIR}/lexers/*.cxx)
add_library(lexilla STATIC ${LEXILLA_SOURCES})
target_include_directories(lexilla SYSTEM PUBLIC ${LEXILLA_DIR}/include PRIVATE ${LEXILLA_DIR}/lexlib ${SCINTILLA_DIR}/include)
