cmake_minimum_required(VERSION 3.14)

project(ksana_tests)

find_package(SQLite3 REQUIRED)
find_package(zstd CONFIG REQUIRED)

add_executable(message_exporter_tests src/message_exporter_tests.cpp)
target_link_libraries(message_exporter_tests PRIVATE ksana SQLite::SQLite3)

if(WIN32 AND SQLite3_INCLUDE_DIR)
    get_filename_component(KSANA_SQLITE_INSTALLED_DIR "${SQLite3_INCLUDE_DIR}" DIRECTORY)
    set(KSANA_SQLITE_RELEASE_DLL "${KSANA_SQLITE_INSTALLED_DIR}/bin/sqlite3.dll")
    set(KSANA_SQLITE_DEBUG_DLL "${KSANA_SQLITE_INSTALLED_DIR}/debug/bin/sqlite3.dll")
    if(EXISTS "${KSANA_SQLITE_RELEASE_DLL}" AND EXISTS "${KSANA_SQLITE_DEBUG_DLL}")
        add_custom_command(TARGET message_exporter_tests POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "$<$<CONFIG:Debug>:${KSANA_SQLITE_DEBUG_DLL}>$<$<NOT:$<CONFIG:Debug>>:${KSANA_SQLITE_RELEASE_DLL}>"
                "$<TARGET_FILE_DIR:message_exporter_tests>"
            VERBATIM
        )
    elseif(EXISTS "${KSANA_SQLITE_RELEASE_DLL}")
        add_custom_command(TARGET message_exporter_tests POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${KSANA_SQLITE_RELEASE_DLL}"
                "$<TARGET_FILE_DIR:message_exporter_tests>"
            VERBATIM
        )
    endif()
endif()

if(WIN32 AND TARGET zstd::libzstd_shared)
    add_custom_command(TARGET message_exporter_tests POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:zstd::libzstd_shared>"
            "$<TARGET_FILE_DIR:message_exporter_tests>"
        VERBATIM
    )
endif()

add_test(NAME message_exporter_tests COMMAND message_exporter_tests)
