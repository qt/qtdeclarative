# Copyright (C) 2026 The Qt Company Ltd.
# SPDX-License-Identifier: BSD-3-Clause

# Decide for which generators to run the tests.
#
# Visual Studio and Makefile generators write per-target build files that copy a custom command
# into every target that needs its output, unless the target depends on another target that
# already owns the command.
# If more than one target ends up with a copy of the same command, the copies can run in
# parallel and race on writing the same output files. See QTBUG-151727.
#
# Ninja and Xcode have a single build graph with one build edge per output, so the issue doesn't
# apply there.
if(RunCMake_GENERATOR MATCHES "^Visual Studio")
    file(GLOB target_build_files "${RunCMake_TEST_BINARY_DIR}/*.vcxproj")
elseif(RunCMake_GENERATOR MATCHES "Makefiles")
    file(GLOB target_build_files "${RunCMake_TEST_BINARY_DIR}/CMakeFiles/*.dir/build.make")
else()
    return()
endif()

# Each command is matched by the tool that is run and by the output file it writes, so that
# the comments, messages and dependency lists in the build files that mention the same tools
# or files don't match.
# The paths can use either unix or win path separators.
# Tool paths that contain spaces are quoted, so they can be followed by a closing quote.
set(commands autogen automoc_parser collect_json qmltyperegistrar)

# Match AUTOMOC commands, which is part of the dep chain when CMake depfiles are used.
set(autogen_name "cmake_autogen")
set(autogen_regex [=[ -E cmake_autogen .*[/\]qml_module_autogen\.dir[/\]AutogenInfo\.json]=])

# The automoc json file list extraction.
set(automoc_parser_name "cmake_automoc_parser")
string(CONCAT automoc_parser_regex
    [=[[/\]cmake_automoc_parser(\.exe)?"? ]=]
    [=[.*--output-file-path .*[/\]meta_types[/\]qml_module_json_file_list\.txt]=])

# The metatypes json collection. Depending on the Qt version, the file name contains the
# build type.
set(collect_json_name "moc --collect-json")
string(CONCAT collect_json_regex
    [=[[/\]moc(\.exe)?"? ]=]
    [=[-o .*[/\]meta_types[/\]qt6qml_module_.*metatypes\.json\.gen --collect-json]=])

# The qml type registration source generation.
set(qmltyperegistrar_name "qmltyperegistrar")
string(CONCAT qmltyperegistrar_regex
    [=[[/\]qmltyperegistrar(\.exe)?"? ]=]
    [=[.* -o .*[/\]qml_module_qmltyperegistrations\.cpp]=])

foreach(command IN LISTS commands)
    set(name "${${command}_name}")
    set(files_with_command "")
    foreach(target_build_file IN LISTS target_build_files)
        file(STRINGS "${target_build_file}" matching_lines REGEX "${${command}_regex}")
        if(matching_lines)
            list(APPEND files_with_command "${target_build_file}")
        endif()
    endforeach()

    list(LENGTH files_with_command count)
    if(count EQUAL 0)
        string(APPEND RunCMake_TEST_FAILED
            "No target build file contains the '${name}' command. "
            "The check needs to be updated.\n")
    elseif(count GREATER 1)
        list(JOIN files_with_command "\n  " files_with_command)
        string(APPEND RunCMake_TEST_FAILED
            "The '${name}' command is part of more than one target build file:\n"
            "  ${files_with_command}\n")
    endif()
endforeach()
