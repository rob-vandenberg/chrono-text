# --- Version ------------------------------------------------------------
# translations.cmake 1.3.176

# --- Version history ----------------------------------------------------
# v1.3.176: Chrono Text in twelve more languages
# v1.2.162: Comment: the window is called Preferences
# v1.0.134: The library's texts from where FetchContent put it
# v1.0.133: The texts of the Chrono C++ library are gathered too
# v0.0.5: Initial release, adapted from Chrono IP Scanner

# Translations with Poedit (cpp-application-requirements.md, section 8.3). US English is written in the code; every
# language is a .po file in translations/, made in Poedit from the template translations/chrono-text.pot.
#
#   cmake --build build --target update_translations
#       gathers every text of the code into translations/chrono-text.ts (Qt's own format) and from that writes
#       translations/chrono-text.pot, the template Poedit opens. The Chrono C++ library carries its own texts.
#
# Every translations/chrono-text_<language>.po is compiled at build time and carried inside the program, under
# :/i18n, with the library's texts in that language beside it as chrono-cpp-library_<language>.qm, and Qt's as
# qtbase_<language>.qm: Qt's file where Qt has the language, our own translations/qt/qtbase_<language>.ts where it has
# not (pt_PT, nb). translations/qt/words_<language>.ts holds the words Qt has differently from the program and the
# library; they go over Qt's, so one word is the same in every window. English needs none of Qt's.

set(CHRONO_TEXT_TRANSLATIONS_DIR "${PROJECT_SOURCE_DIR}/translations")

add_custom_target(update_translations
    COMMAND Qt6::lupdate -silent -locations relative -extensions cpp,h
            "${PROJECT_SOURCE_DIR}/src"
            -ts "${CHRONO_TEXT_TRANSLATIONS_DIR}/chrono-text.ts"
    COMMAND Qt6::lconvert -i "${CHRONO_TEXT_TRANSLATIONS_DIR}/chrono-text.ts"
            -o "${CHRONO_TEXT_TRANSLATIONS_DIR}/chrono-text.pot" -of pot
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    COMMENT "Gathering the texts into translations/chrono-text.ts and chrono-text.pot"
    VERBATIM
)

# Compiles every .po into a .qm and carries them inside the given target.
function(chrono_text_add_translations target)
    file(GLOB po_files CONFIGURE_DEPENDS "${CHRONO_TEXT_TRANSLATIONS_DIR}/chrono-text_*.po")
    set(qm_files "")
    foreach(po_file IN LISTS po_files)
        get_filename_component(name "${po_file}" NAME_WE)
        set(qm_file "${CMAKE_CURRENT_BINARY_DIR}/i18n/${name}.qm")
        add_custom_command(
            OUTPUT "${qm_file}"
            COMMAND Qt6::lconvert -i "${po_file}" -o "${qm_file}" -of qm
            DEPENDS "${po_file}"
            VERBATIM
        )
        list(APPEND qm_files "${qm_file}")
        string(REGEX REPLACE "^chrono-text_" "" code "${name}")
        set(library_po "${chrono_cpp_library_SOURCE_DIR}/translations/chrono-cpp-library_${code}.po")
        if(EXISTS "${library_po}")
            set(library_qm "${CMAKE_CURRENT_BINARY_DIR}/i18n/chrono-cpp-library_${code}.qm")
            add_custom_command(
                OUTPUT "${library_qm}"
                COMMAND Qt6::lconvert -i "${library_po}" -o "${library_qm}" -of qm
                DEPENDS "${library_po}"
                VERBATIM
            )
            list(APPEND qm_files "${library_qm}")
        elseif(NOT code STREQUAL "en_US")
            message(FATAL_ERROR "The library's texts in '${code}' are missing: ${library_po}")
        endif()
        if(code MATCHES "^en")
            continue()
        endif()
        set(qt_qm "${CMAKE_CURRENT_BINARY_DIR}/i18n/qtbase_${code}.qm")
        set(own_ts "${CHRONO_TEXT_TRANSLATIONS_DIR}/qt/qtbase_${code}.ts")
        set(qt_shipped "${QT6_INSTALL_PREFIX}/${QT6_INSTALL_TRANSLATIONS}/qtbase_${code}.qm")
        if(EXISTS "${own_ts}")
            add_custom_command(
                OUTPUT "${qt_qm}"
                COMMAND Qt6::lconvert -i "${own_ts}" -o "${qt_qm}" -of qm
                DEPENDS "${own_ts}"
                VERBATIM
            )
        elseif(EXISTS "${qt_shipped}")
            set(own_words "${CHRONO_TEXT_TRANSLATIONS_DIR}/qt/words_${code}.ts")
            if(EXISTS "${own_words}")
                add_custom_command(
                    OUTPUT "${qt_qm}"
                    COMMAND Qt6::lconvert -i "${qt_shipped}" -i "${own_words}" -o "${qt_qm}" -of qm
                    DEPENDS "${qt_shipped}" "${own_words}"
                    VERBATIM
                )
            else()
                configure_file("${qt_shipped}" "${qt_qm}" COPYONLY)
            endif()
        else()
            message(FATAL_ERROR "Qt's own texts in '${code}' are missing: ${qt_shipped}")
        endif()
        list(APPEND qm_files "${qt_qm}")
    endforeach()
    if(qm_files)
        qt_add_resources(${target} chrono_text_translations
            PREFIX "/i18n"
            BASE "${CMAKE_CURRENT_BINARY_DIR}/i18n"
            FILES ${qm_files}
        )
    endif()
endfunction()
