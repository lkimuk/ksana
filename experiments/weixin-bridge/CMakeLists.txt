cmake_minimum_required(VERSION 3.21)

if(NOT WIN32)
    message(WARNING "The experimental Weixin bridge currently supports Windows only")
    return()
endif()

find_package(SQLite3 REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(zstd CONFIG REQUIRED)
add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN)
if(MSVC)
    add_compile_options(/utf-8)
endif()

add_library(ksana_bridge_protocol STATIC
    src/bridge_protocol.cpp
    src/named_pipe.cpp
)
target_include_directories(ksana_bridge_protocol PUBLIC include)
target_link_libraries(ksana_bridge_protocol PUBLIC advapi32)
target_compile_features(ksana_bridge_protocol PUBLIC cxx_std_20)

add_library(ksana_bridge_service STATIC
    src/adapter_client.cpp
    src/bridge_config.cpp
    src/bridge_router.cpp
    src/bridge_state.cpp
    src/database_change_monitor.cpp
    src/live_message_source.cpp
)
target_include_directories(ksana_bridge_service PUBLIC include)
target_link_libraries(ksana_bridge_service PUBLIC
    ksana
    ksana_bridge_protocol
    SQLite::SQLite3
    Crypt32
)
target_compile_features(ksana_bridge_service PUBLIC cxx_std_20)

add_executable(ksana-bridge src/bridge_main.cpp)
target_link_libraries(ksana-bridge PRIVATE ksana_bridge_service)

set(KSANA_BRIDGE_RUNTIME_DLLS)
if(SQLite3_INCLUDE_DIR)
    get_filename_component(KSANA_BRIDGE_SQLITE_ROOT "${SQLite3_INCLUDE_DIR}" DIRECTORY)
    if(EXISTS "${KSANA_BRIDGE_SQLITE_ROOT}/bin/sqlite3.dll")
        list(APPEND KSANA_BRIDGE_RUNTIME_DLLS "${KSANA_BRIDGE_SQLITE_ROOT}/bin/sqlite3.dll")
    endif()
endif()
if(TARGET zstd::libzstd_shared)
    list(APPEND KSANA_BRIDGE_RUNTIME_DLLS "$<TARGET_FILE:zstd::libzstd_shared>")
endif()
if(OPENSSL_INCLUDE_DIR)
    get_filename_component(KSANA_BRIDGE_OPENSSL_ROOT "${OPENSSL_INCLUDE_DIR}" DIRECTORY)
    file(GLOB KSANA_BRIDGE_OPENSSL_DLLS CONFIGURE_DEPENDS
        "${KSANA_BRIDGE_OPENSSL_ROOT}/bin/libcrypto*.dll"
    )
    list(APPEND KSANA_BRIDGE_RUNTIME_DLLS ${KSANA_BRIDGE_OPENSSL_DLLS})
endif()

function(ksana_bridge_deploy_runtime target)
    if(KSANA_BRIDGE_RUNTIME_DLLS)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${KSANA_BRIDGE_RUNTIME_DLLS}
                "$<TARGET_FILE_DIR:${target}>"
            COMMAND_EXPAND_LISTS
        )
    endif()
endfunction()

ksana_bridge_deploy_runtime(ksana-bridge)

add_library(ksana-weixin-adapter SHARED
    src/adapter.cpp
    src/weixin_fingerprint.cpp
)
target_include_directories(ksana-weixin-adapter PRIVATE include)
target_link_libraries(ksana-weixin-adapter PRIVATE
    ksana_bridge_protocol
    bcrypt
    version
)
set_target_properties(ksana-weixin-adapter PROPERTIES
    OUTPUT_NAME "ksana-weixin-adapter"
)

if(BUILD_TESTING)
    add_executable(ksana_bridge_tests tests/bridge_tests.cpp)
    target_link_libraries(ksana_bridge_tests PRIVATE ksana_bridge_service)
    ksana_bridge_deploy_runtime(ksana_bridge_tests)
    add_test(NAME ksana_bridge_tests COMMAND ksana_bridge_tests)
endif()

configure_file(bridge.conf.example bridge.conf.example COPYONLY)
