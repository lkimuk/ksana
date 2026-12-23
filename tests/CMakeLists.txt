cmake_minimum_required(VERSION 3.14)

project(ksana_tests)

find_package(SQLite3 REQUIRED)
find_package(zstd CONFIG REQUIRED)

function(add_ksana_test name source)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE ksana SQLite::SQLite3)

    if(WIN32 AND SQLite3_INCLUDE_DIR)
        get_filename_component(KSANA_SQLITE_INSTALLED_DIR "${SQLite3_INCLUDE_DIR}" DIRECTORY)
        set(KSANA_SQLITE_RELEASE_DLL "${KSANA_SQLITE_INSTALLED_DIR}/bin/sqlite3.dll")
        set(KSANA_SQLITE_DEBUG_DLL "${KSANA_SQLITE_INSTALLED_DIR}/debug/bin/sqlite3.dll")
        if(EXISTS "${KSANA_SQLITE_RELEASE_DLL}" AND EXISTS "${KSANA_SQLITE_DEBUG_DLL}")
            add_custom_command(TARGET ${name} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "$<$<CONFIG:Debug>:${KSANA_SQLITE_DEBUG_DLL}>$<$<NOT:$<CONFIG:Debug>>:${KSANA_SQLITE_RELEASE_DLL}>"
                    "$<TARGET_FILE_DIR:${name}>"
                VERBATIM
            )
        elseif(EXISTS "${KSANA_SQLITE_RELEASE_DLL}")
            add_custom_command(TARGET ${name} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${KSANA_SQLITE_RELEASE_DLL}"
                    "$<TARGET_FILE_DIR:${name}>"
                VERBATIM
            )
        endif()
    endif()

    if(WIN32 AND TARGET zstd::libzstd_shared)
        add_custom_command(TARGET ${name} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "$<TARGET_FILE:zstd::libzstd_shared>"
                "$<TARGET_FILE_DIR:${name}>"
            VERBATIM
        )
    endif()

    add_test(NAME ${name} COMMAND ${name})
endfunction()

add_ksana_test(message_exporter_tests src/message_exporter_tests.cpp)
add_ksana_test(moment_tests src/moment_tests.cpp)
add_ksana_test(key_cache_tests src/key_cache_tests.cpp)
add_ksana_test(database_snapshot_tests src/database_snapshot_tests.cpp)
add_ksana_test(parallel_tests src/parallel_tests.cpp)
add_test(NAME parallel_configured COMMAND parallel_tests 8)
set_tests_properties(parallel_configured PROPERTIES ENVIRONMENT "KSANA_PARALLEL_WORKERS=8")
add_test(NAME parallel_malformed COMMAND parallel_tests auto)
set_tests_properties(parallel_malformed PROPERTIES ENVIRONMENT "KSANA_PARALLEL_WORKERS=8oops")
add_ksana_test(parallel_decrypt_tests src/parallel_decrypt_tests.cpp)
add_executable(decrypt_benchmarks EXCLUDE_FROM_ALL src/decrypt_benchmarks.cpp)
target_link_libraries(decrypt_benchmarks PRIVATE ksana SQLite::SQLite3)
