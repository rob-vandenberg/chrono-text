# What makes the program one of Windows: its own icon and its version in the file, and the list of file kinds for the setup.
# --- Version ------------------------------------------------------------
# cmake/windows_program.cmake 2.0.195

# --- Version history ----------------------------------------------------
# v2.0.195: The former file that the setup deletes
# v1.3.175: Initial release

function(chrono_text_make_windows_program target)
    # The icon is made from art/chrono-text.svg at every build: no .ico is kept
    add_executable(windows_icon ${CMAKE_SOURCE_DIR}/cmake/windows_icon.cpp)
    target_link_libraries(windows_icon PRIVATE Qt6::Gui Qt6::Svg)
    set(icon ${CMAKE_BINARY_DIR}/chrono-text.ico)
    add_custom_command(OUTPUT ${icon}
        COMMAND ${CMAKE_COMMAND} -E env --modify PATH=path_list_prepend:$<SHELL_PATH:$<TARGET_FILE_DIR:Qt6::Core>>
                $<TARGET_FILE:windows_icon> ${CMAKE_SOURCE_DIR}/art/chrono-text.svg ${icon}
        DEPENDS windows_icon ${CMAKE_SOURCE_DIR}/art/chrono-text.svg
        COMMENT "Making the icon of the program" VERBATIM)
    configure_file(${CMAKE_SOURCE_DIR}/packaging/chrono-text.rc.in ${CMAKE_BINARY_DIR}/chrono-text.rc @ONLY)
    set_source_files_properties(${CMAKE_BINARY_DIR}/chrono-text.rc PROPERTIES OBJECT_DEPENDS ${icon})
    target_sources(${target} PRIVATE ${CMAKE_BINARY_DIR}/chrono-text.rc ${icon})

    # Every extension of every language, one a line, for packaging/chrono-text.iss
    set(languages ${CMAKE_SOURCE_DIR}/data/langs.xml ${CMAKE_SOURCE_DIR}/data/more_langs.xml)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${languages})
    set(extensions "")
    foreach(file ${languages})
        file(STRINGS ${file} lines REGEX "<Language .* ext=\"[^\"]+\"")
        foreach(line ${lines})
            string(REGEX REPLACE ".* ext=\"([^\"]+)\".*" "\\1" found "${line}")
            string(REPLACE " " ";" found "${found}")
            list(APPEND extensions ${found})
        endforeach()
    endforeach()
    list(REMOVE_DUPLICATES extensions)
    list(SORT extensions)
    string(REPLACE ";" "\n" extensions "${extensions}")
    file(WRITE ${CMAKE_BINARY_DIR}/windows-file-types.txt "${extensions}\n")

    # What the setup deletes: 2.0.193 and 2.0.194 had the shortcuts of the reference program in another format
    file(WRITE ${CMAKE_BINARY_DIR}/windows-former-file.txt "keyboard-shortcuts\\${CHRONO_TEXT_REFERENCE_NAME}.json\n")
endfunction()
