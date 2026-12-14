# --- Version ------------------------------------------------------------
# scintilla.cmake 0.0.2

# --- Version history ----------------------------------------------------
# v0.0.2: Initial release: Scintilla's own Qt widget, built from the unchanged source in third_party/scintilla

set(SCINTILLA_DIR ${CMAKE_SOURCE_DIR}/third_party/scintilla)
file(GLOB SCINTILLA_CORE_SOURCES ${SCINTILLA_DIR}/src/*.cxx)
add_library(scintilla_qt STATIC
    ${SCINTILLA_CORE_SOURCES}
    ${SCINTILLA_DIR}/qt/ScintillaEditBase/PlatQt.cpp
    ${SCINTILLA_DIR}/qt/ScintillaEditBase/ScintillaQt.cpp
    ${SCINTILLA_DIR}/qt/ScintillaEditBase/ScintillaEditBase.cpp
    ${SCINTILLA_DIR}/qt/ScintillaEditBase/ScintillaEditBase.h
    ${SCINTILLA_DIR}/qt/ScintillaEditBase/ScintillaQt.h
)
# The widget's own header needs src/ too; SYSTEM keeps the library's warnings out of Chrono Text's build
target_include_directories(scintilla_qt SYSTEM PUBLIC ${SCINTILLA_DIR}/include ${SCINTILLA_DIR}/src
                                                      ${SCINTILLA_DIR}/qt/ScintillaEditBase)
target_compile_definitions(scintilla_qt PUBLIC SCINTILLA_QT=1 PRIVATE MAKING_LIBRARY=1 $<$<CONFIG:Release>:NDEBUG=1>)
target_link_libraries(scintilla_qt PUBLIC Qt6::Widgets Qt6::Core5Compat)
