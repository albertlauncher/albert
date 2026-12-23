cmake_minimum_required(VERSION 3.23)  # FILE SETS

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

#
# Adds a plugin target called "${PROJECT_NAME}" and does whatever it takes to reduce the
# boilerplate to the minimum. albert_plugin_* functions work on this target.
#
# Expects a metadata.json file in the source directory. Supported metadata keys are:
#
# |            Parameter |     Type     | Notes                                                    |
# |---------------------:|:------------:|----------------------------------------------------------|
# |                   id |   Reserved   | PROJECT_NAME added by CMake.                             |
# |              version |   Reserved   | PROJECT_VERSION added by CMake.                          |
# |         translations |   Reserved   | Added by CMake.                                          |
# |                 name | local string | Human readable name.                                     |
# |          description | local string | Brief, imperative description, e.g. "Open files".        |
# |              license |    string    | SPDX license identifier. E.g. BSD-2-Clause, MIT, …       |
# |                  url |    string    | Browsable online source code                             |
# |           readme_url |    string    | Online README                                            |
# |              authors | string list  | List of copyright holders. Preferably GitHub usernames.  |
# |          maintainers | string list  | List of maintainers. Preferably GitHub usernames.        |
# | runtime_dependencies | string list  | Default: `[]`. Required libraries.                       |
# |  binary_dependencies | string list  | Default: `[]`. Required executables.                     |
# |  plugin_dependencies | string list  | Default: `[]`. Required plugins.                         |
# |              credits | string list  | Default: `[]`. Attributions with licenses and such.      |
# |             loadtype |    string    | Default: `user`. `frontend` or `user`.                   |
#
# Note: Local string types can be used to localize the metadata. (e.g. "name[de]": "Anwendungen")
#
function(albert_plugin_add)
    _kebab_to_pascal_case(_plugin_pascal_name "${PROJECT_NAME}")
    set(_plugin_package_name "Albert${_plugin_pascal_name}")
    set(_plugin_export_name "${_plugin_package_name}Targets")
    set(_plugin_package_dir "${CMAKE_INSTALL_LIBDIR}/cmake/${_plugin_package_name}")

    add_library(${PROJECT_NAME} SHARED)
    add_library("Albert::${_plugin_pascal_name}" ALIAS ${PROJECT_NAME})

    #get_target_property(ALBERT_PCM albert::libalbert CXX_MODULES_DEBUG)
    target_compile_options(${PROJECT_NAME} PRIVATE
        #"-fmodules-ts"
        #"-fmodule-file=${ALBERT_PCM}"
        "-fmodule-file=albert=${CMAKE_BINARY_DIR}/CMakeFiles/libalbert.dir/albert.pcm"
    )

    get_target_property(LIB_CXX_STANDARD Albert::Core CXX_STANDARD)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        CXX_EXTENSIONS OFF
        CXX_STANDARD ${LIB_CXX_STANDARD}
        CXX_STANDARD_REQUIRED ON
        AUTOMOC ON
        AUTORCC ON
        AUTOUIC ON
        CXX_VISIBILITY_PRESET hidden
        EXPORT_NAME "${_plugin_pascal_name}" # If not set, the logical target name is used.
        PREFIX ""  # no libfoo
        VISIBILITY_INLINES_HIDDEN ON
    )

    # For files like metadata.json, generated source or config files
    target_include_directories(${PROJECT_NAME} PRIVATE ${PROJECT_BINARY_DIR})

    # Add README.md to sources for IDE convenience
    target_sources(${PROJECT_NAME} PRIVATE README.md)

    # Require usage of string literals
    target_compile_definitions(${PROJECT_NAME} PRIVATE QT_NO_CAST_FROM_ASCII)

    # Let ALBERT_PLUGIN trigger MOC. Append. There are defaults.
    set_property(TARGET ${PROJECT_NAME} APPEND PROPERTY AUTOMOC_MACRO_NAMES "ALBERT_PLUGIN")

    # Link against the core library
    target_link_libraries(${PROJECT_NAME} PRIVATE Albert::Core)

    _generate_metadata()

    # Install the target
    install(TARGETS ${PROJECT_NAME}
        EXPORT ${_plugin_export_name}
        FILE_SET HEADERS DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}/albert
    )

    # Install a targets file in install tree
    install(EXPORT ${_plugin_export_name}
        FILE "${_plugin_export_name}.cmake"
        NAMESPACE Albert::
        DESTINATION "${_plugin_package_dir}"
    )

    # Install package config and version file
    set(_config_file "${CMAKE_CURRENT_BINARY_DIR}/${_plugin_package_name}Config.cmake")
    set(_version_file "${CMAKE_CURRENT_BINARY_DIR}/${_plugin_package_name}ConfigVersion.cmake")
    configure_package_config_file(
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/PluginConfig.cmake.in"
        "${_config_file}"
        INSTALL_DESTINATION "${_plugin_package_dir}"
    )
    write_basic_package_version_file(
        "${_version_file}"
        VERSION "${PROJECT_VERSION}"
        COMPATIBILITY AnyNewerVersion
    )
    install(FILES "${_config_file}" "${_version_file}" DESTINATION "${_plugin_package_dir}")

endfunction()

#
# albert_plugin_api(<public_header_directory>)
#
# Adds the directory's header files recursively to the public header file set.
#
function(albert_plugin_api _include_directory)

    if (NOT IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/${_include_directory}")
        message(FATAL_ERROR "Invalid include directory: ${_include_directory}")
    endif()

    file(GLOB_RECURSE _headers CONFIGURE_DEPENDS "${_include_directory}/*.h")

    if(NOT _headers)
        message(FATAL_ERROR "No header files found in ${_include_directory}")
    endif()

    # Populate the public header set
    target_sources(${PROJECT_NAME}
        PUBLIC
            FILE_SET HEADERS
            BASE_DIRS "${_include_directory}"
            FILES ${_headers}
    )

endfunction()

#
# albert_plugin_include_directories([<item>...]
#                                   [{INTERFACE|PUBLIC|PRIVATE} <item>...]...)
#
# Adds include directories to use when compiling the plugin.
#
# The default scope is PRIVATE; explicit scopes can follow. See CMake `target_include_directories`
# for details.
#
# If called without arguments, includes `src` privately if it exists.
#
function(albert_plugin_include_directories)
    target_include_directories(${PROJECT_NAME} PRIVATE ${ARGV})
endfunction()

#
# albert_plugin_sources([<file>...]
#                       [GLOB <pattern>...]
#                       [GLOB_RECURSE <pattern>...]
#                       [BASE <base_directory>])
#
# Adds files to the private plugin sources.
#
# GLOB and GLOB_RECURSE work according to the CMake `file(…)` command.
#
# If called without arguments and `src/` exists, performs `GLOB src/*`.
#
function(albert_plugin_sources)
    _expand_file_spec(_sources ${ARGV})
    target_sources(${PROJECT_NAME} PRIVATE ${_sources})
endfunction()

#
# albert_plugin_compile_options([<item>...]
#                               [{INTERFACE|PUBLIC|PRIVATE} <item>...]...)
#
# Adds compile options to the plugin target.
#
# The default scope is PRIVATE; explicit scopes can follow. See CMake `target_compile_options` for
# details.
#
function(albert_plugin_compile_options)
    target_compile_options(${PROJECT_NAME} PRIVATE ${ARGV})
endfunction()

#
# albert_plugin_link_libraries([<item>...]
#                              [{INTERFACE|PUBLIC|PRIVATE} <item>...]...)
#
# Links the plugin to the given libraries.
#
# The default scope is PRIVATE; explicit scopes can follow. See `target_link_libraries` for details.
#
function(albert_plugin_link_libraries)
    target_link_libraries(${PROJECT_NAME} PRIVATE ${ARGV})
endfunction()

#
# albert_plugin_dbus_interface(XML <xml_interface_spec> [INCLUDE <header>])
#
# Generates a D-Bus interface from an XML specification and adds the XML and generated sources to
# the plugin. INCLUDE specifies an additional header.
#
function(albert_plugin_dbus_interface)
    set(options)
    set(one_value_args XML INCLUDE)
    set(multi_value_args)
    cmake_parse_arguments(ARG_DBUS "${options}" "${one_value_args}" "${multi_value_args}" ${ARGV})

    get_filename_component(ARG_DBUS_XML_BASENAME ${ARG_DBUS_XML} NAME_WE)

    set_source_files_properties(${ARG_DBUS_XML} PROPERTIES NO_NAMESPACE ON)

    if(ARG_DBUS_INCLUDE)
        set_source_files_properties(${ARG_DBUS_XML} PROPERTIES INCLUDE ${ARG_DBUS_INCLUDE})
    endif()

    qt_add_dbus_interface(DBUS_SRCS ${ARG_DBUS_XML} ${ARG_DBUS_XML_BASENAME})

    target_sources(${PROJECT_NAME} PRIVATE
        ${ARG_DBUS_XML}
        ${DBUS_SRCS}
    )
endfunction()

#
# albert_plugin_add_translations([<file>...]
#                                [GLOB <pattern>...]
#                                [GLOB_RECURSE <pattern>...]
#                                [BASE <base_directory>]
#                                [SOURCES [<file>...]
#                                         [GLOB <pattern>...]
#                                         [GLOB_RECURSE <pattern>...]
#                                         [BASE <base_directory>]])
#
# Adds translations to the plugin.
#
# GLOB and GLOB_RECURSE work according to the CMake `file(…)` command.
#
# SOURCES may be used to add source files that are not part of the plugin sources.
#
# Requires Qt6 LinguistTools.
#
function(albert_plugin_add_translations)

    # TODO ubuntu 26.04
    # qt_add_translations improves greatly with 6.7/6.8
    # for now plural files are full translation files with empty singulars
    # sure one could build custom targets and such but since this already
    # implemented in recent qt versions it's not worth the effort

    find_package(Qt6 6.0 REQUIRED COMPONENTS
        Core  # required by LinguistTools
        LinguistTools
    )

    cmake_parse_arguments(PARSE_ARGV 0 ARG "" "" "SOURCES")

    _expand_file_spec(_translation_files ${ARG_UNPARSED_ARGUMENTS})

    if (ARG_SOURCES)
        _expand_file_spec(ARG_SOURCES ${ARG_SOURCES})
    endif()

    qt_add_translations(
        ${PROJECT_NAME}
        TS_FILES ${_translation_files}
        SOURCES ${ARG_SOURCES}  # okay if empty
        LUPDATE_OPTIONS
          # -no-obsolete
          -locations none
        # QM_FILES_OUTPUT_VARIABLE QM_FILES
    )

    # install(FILES ${QM_FILES} DESTINATION "${CMAKE_INSTALL_DATADIR}/albert/i18n")

endfunction()

#
# albert_plugin(
#      [INCLUDE ...]
#      [SOURCES ...]
#      [LINK ...]
#      [I18N_SOURCES ...]
# )
#
# Convenience function covering the most prevalent use case by calling the albert_plugin_*
# function with sensible defaults.
#
# - Adds a plugin target using `albert_plugin_add`.
# - Calls `albert_plugin_api` with `./include` if it exists.
# - Calls `albert_plugin_include_directories` passing INCLUDE arguments if specified.
# - Calls `albert_plugin_sources` passing SOURCES arguments if specified.
#   If not specified and `src/` exists, `src/` is added to the include directories and *.h, *.cpp,
#   *.mm and *.ui files in `src/` and *.qrc files in the `resources/` directory are used.
# - Calls `albert_plugin_link_libraries` with LINK arguments if specified.
# - Calls `albert_plugin_add_translations` with I18N_SOURCES arguments if specified.
#
# See the respective function documentation for details on parameters.
#
# If you need more control, call the respective functions directly instead of using this function.
#
# INCLUDE
#     Additional include directories to use.
#
# SOURCES
#     Plugin source files.
#
# LINK
#     List of libraries to link.
#
# I18N_SOURCES
#     List of source files used to extract strings. If unspecified defaults to the target sources.
#
function(albert_plugin)

    set(arg_list INCLUDE SOURCES LINK I18N_SOURCES)
    cmake_parse_arguments(PARSE_ARGV 0 ARG "" "" "${arg_list}")

    albert_plugin_add()

    if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/include")
        albert_plugin_api("include")
    endif()

    if (ARG_INCLUDE)
        albert_plugin_include_directories(${ARG_INCLUDE})
    endif()

    if (ARG_SOURCES)
        albert_plugin_sources(${ARG_SOURCES})
    elseif(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/src")
        albert_plugin_include_directories("src")
        albert_plugin_sources(GLOB
            "src/*.h"
            "src/*.cpp"
            "src/*.mm"
            "src/*.ui"
            "resources/*.qrc"
        )
    endif()

    if (ARG_LINK)
        albert_plugin_link_libraries(${ARG_LINK})
    endif()

    if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/i18n")
        file(GLOB _translation_files "i18n/*.ts")
        message(STATUS "Adding translations: ${_translation_files}")
        albert_plugin_add_translations("${_translation_files}" SOURCES "${ARG_I18N_SOURCES}")
    endif()

endfunction()

# -- PRIVATE API: DO NOT USE! ----------------------------------------------------------------------

function(_generate_metadata)

    if (NOT DEFINED PROJECT_VERSION)
        message(FATAL_ERROR "Plugin version is undefined")
    endif()

    file(READ "${PROJECT_SOURCE_DIR}/metadata.json" _md)

    string(JSON _md SET ${_md} "id" "\"${PROJECT_NAME}\"")

    string(JSON _md SET ${_md} "version" "\"${PROJECT_VERSION}\"")

    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/metadata.json" "${_md}")

    target_sources(${PROJECT_NAME} PRIVATE
        "${PROJECT_SOURCE_DIR}/metadata.json"
        "${PROJECT_BINARY_DIR}/metadata.json"
    )

endfunction()

function(_kebab_to_pascal_case output_variable kebab_case)

    string(REPLACE "-" ";" _parts "${kebab_case}")
    string(REPLACE "_" ";" _parts "${_parts}")
    set(_pascal_case "")
    foreach(_part IN LISTS _parts)
        string(SUBSTRING "${_part}" 0 1 _initial)
        string(TOUPPER "${_initial}" _initial)
        string(SUBSTRING "${_part}" 1 -1 _remainder)
        string(APPEND _pascal_case "${_initial}${_remainder}")
    endforeach()
    set(${output_variable} ${_pascal_case} PARENT_SCOPE)

endfunction()

#
# _expand_file_spec(<output_variable>
#                   [<file>...]
#                   [GLOB <pattern>...]
#                   [GLOB_RECURSE <pattern>...]
#                   [BASE <base_directory>])
#
function(_expand_file_spec output_var)

    cmake_parse_arguments(PARSE_ARGV 1 ARG "" "BASE" "GLOB;GLOB_RECURSE")

    set(_base "")
    if(ARG_BASE)
        set(_base "${ARG_BASE}/")
    endif()

    set(_sources "")
    foreach(_file ${ARG_UNPARSED_ARGUMENTS})
        list(APPEND _sources "${_base}${_file}")
    endforeach()

    if(ARG_GLOB)
        set(_glob_patterns "")
        foreach(_pat ${ARG_GLOB})
            list(APPEND _glob_patterns "${_base}${_pat}")
        endforeach()
        file(GLOB _glob_sources ${_glob_patterns})
    endif()

    if(ARG_GLOB_RECURSE)
        set(_glob_recurse_patterns "")
        foreach(_pat ${ARG_GLOB_RECURSE})
            list(APPEND _glob_recurse_patterns "${_base}${_pat}")
        endforeach()
        file(GLOB_RECURSE _glob_recurse_sources ${_glob_recurse_patterns})
    endif()

    set(${output_var} ${_sources} ${_glob_sources} ${_glob_recurse_sources} PARENT_SCOPE)

endfunction()
