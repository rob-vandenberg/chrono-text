# uchardet, which recognises a file's character set (decision 13): UCHARDET_TARGET is what the program links with.
# On Linux it is the system's own library. Windows has none, so there it is built along from its unchanged source in third_party/ (SOURCES.md
# there says which release), without its own tool and tests. Its licence is third_party/uchardet/COPYING.
# --- Version ------------------------------------------------------------
# cmake/uchardet.cmake 1.2.172

# --- Version history ----------------------------------------------------
# v1.2.172: Initial release

if(NOT WIN32)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(UCHARDET REQUIRED IMPORTED_TARGET uchardet)
    set(UCHARDET_TARGET PkgConfig::UCHARDET)
    return()
endif()

set(UCHARDET_DIR ${CMAKE_SOURCE_DIR}/third_party/uchardet)
file(GLOB UCHARDET_SOURCES ${UCHARDET_DIR}/src/*.cpp ${UCHARDET_DIR}/src/LangModels/*.cpp)
add_library(uchardet STATIC ${UCHARDET_SOURCES})
set_target_properties(uchardet PROPERTIES AUTOMOC OFF)
# The program includes it as <uchardet/uchardet.h>, as an installed one
configure_file(${UCHARDET_DIR}/src/uchardet.h ${CMAKE_BINARY_DIR}/uchardet-include/uchardet/uchardet.h COPYONLY)
target_include_directories(uchardet SYSTEM PUBLIC ${CMAKE_BINARY_DIR}/uchardet-include)
set(UCHARDET_TARGET uchardet)
