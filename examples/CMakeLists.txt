cmake_minimum_required(VERSION 3.14)

project(ksana_example)

find_package(SQLite3 REQUIRED)
find_package(zstd CONFIG REQUIRED)
set(KSANA_SQLITE_TARGET SQLite::SQLite3)

if(WIN32 AND SQLite3_INCLUDE_DIR)
    set(KSANA_RUNTIME_DLLS)

    get_filename_component(KSANA_SQLITE_INSTALLED_DIR "${SQLite3_INCLUDE_DIR}" DIRECTORY)
    set(KSANA_SQLITE_RELEASE_DLL "${KSANA_SQLITE_INSTALLED_DIR}/bin/sqlite3.dll")
    set(KSANA_SQLITE_DEBUG_DLL "${KSANA_SQLITE_INSTALLED_DIR}/debug/bin/sqlite3.dll")
    if(EXISTS "${KSANA_SQLITE_RELEASE_DLL}" AND EXISTS "${KSANA_SQLITE_DEBUG_DLL}")
        list(APPEND KSANA_RUNTIME_DLLS
            "$<$<CONFIG:Debug>:${KSANA_SQLITE_DEBUG_DLL}>$<$<NOT:$<CONFIG:Debug>>:${KSANA_SQLITE_RELEASE_DLL}>"
        )
    elseif(EXISTS "${KSANA_SQLITE_RELEASE_DLL}")
        list(APPEND KSANA_RUNTIME_DLLS "${KSANA_SQLITE_RELEASE_DLL}")
    endif()

    if(TARGET zstd::libzstd_shared)
        list(APPEND KSANA_RUNTIME_DLLS "$<TARGET_FILE:zstd::libzstd_shared>")
    endif()
endif()

file(GLOB SOURCE_FILES src/*.cpp)
list(LENGTH SOURCE_FILES SRC_FILES_SIZE)
message(STATUS "Found ${SRC_FILES_SIZE} source files of examples")
foreach(source_file ${SOURCE_FILES})
    get_filename_component(file_name ${source_file} NAME)
    string(REPLACE ".cpp" "" name ${file_name})
    message(STATUS " ${name}")
    add_executable(${name} "src/${name}.cpp")
    target_link_libraries(${name} PRIVATE ksana ${KSANA_SQLITE_TARGET})
    if(WIN32 AND name STREQUAL "probe_weixin_message_send")
        target_link_libraries(${name} PRIVATE bcrypt dbghelp)
    endif()
    if(KSANA_RUNTIME_DLLS)
        add_custom_command(TARGET ${name} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${KSANA_RUNTIME_DLLS}
                "$<TARGET_FILE_DIR:${name}>"
            VERBATIM
        )
    endif()
endforeach()
