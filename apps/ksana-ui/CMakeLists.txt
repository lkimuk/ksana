cmake_minimum_required(VERSION 3.21)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(DEFAULT_QT_PREFIX "C:/Qt/6.11.1/msvc2022_64")
if(DEFINED ENV{QT_PREFIX} AND NOT "$ENV{QT_PREFIX}" STREQUAL "")
    set(DEFAULT_QT_PREFIX "$ENV{QT_PREFIX}")
endif()
set(KSANA_QT_PREFIX "${DEFAULT_QT_PREFIX}" CACHE PATH "Qt 6 installation prefix")
if(EXISTS "${KSANA_QT_PREFIX}")
    list(APPEND CMAKE_PREFIX_PATH "${KSANA_QT_PREFIX}")
endif()

find_package(Qt6 QUIET COMPONENTS Core Gui Quick Qml QuickControls2 Concurrent LinguistTools)
if(NOT Qt6_FOUND)
    message(WARNING "Qt6 was not found; skipping ksana-ui. Set KSANA_QT_PREFIX or CMAKE_PREFIX_PATH to a Qt 6 install.")
    return()
endif()

qt_standard_project_setup(REQUIRES 6.5)

set(KSANA_UI_SOURCES
    core/AppInitializer.cpp
    core/AppInitializer.h
    core/ApplicationController.cpp
    core/ApplicationController.h
    core/WindowChrome.cpp
    core/WindowChrome.h
    controller/ChatAnalysis.cpp
    controller/ChatAnalysis.h
    service/ChatStatistics.cpp
    service/ChatStatistics.h
    service/ChatInsights.cpp
    service/ChatInsights.h
    service/ChatKeywords.cpp
    service/ChatKeywords.h
    service/ChatPeople.cpp
    service/ChatPeople.h
    service/ChatTokenizer.cpp
    service/ChatTokenizer.h
    service/ChatTerms.cpp
    service/ChatTerms.h
    controller/DatabaseController.cpp
    controller/DatabaseController.h
    controller/DecryptionController.cpp
    controller/DecryptionController.h
    controller/ImageRecoveryController.cpp
    controller/ImageRecoveryController.h
    controller/MessageController.cpp
    controller/MessageController.h
    controller/MomentController.cpp
    controller/MomentController.h
    model/ArtifactListModel.cpp
    model/ArtifactListModel.h
    model/ChatConversationListModel.cpp
    model/ChatConversationListModel.h
    model/ChatMessageListModel.cpp
    model/ChatMessageListModel.h
    model/DatabaseListModel.cpp
    model/DatabaseListModel.h
    model/ImageRecoveryListModel.cpp
    model/ImageRecoveryListModel.h
    model/MomentListModel.cpp
    model/MomentListModel.h
    service/ChatEmoticons.cpp
    service/ChatEmoticons.h
    service/UiPaths.cpp
    service/UiPaths.h
    service/WorkflowRoles.cpp
    service/WorkflowRoles.h
)

set(KSANA_ANALYSIS_LIBS)
if(WIN32)
    # Windows 10 includes ICU dictionary-based Chinese word segmentation.
    list(APPEND KSANA_ANALYSIS_LIBS icu)
endif()

# Embed the dictionaries in both binaries: a release must not depend on the
# working directory, a Python install or a runtime download.
set(KSANA_JIEBA_DIR "${PROJECT_SOURCE_DIR}/third_party/cppjieba")
function(ksana_chat_resources target)
    qt_add_resources(${target} "${target}_lexicon" PREFIX "/chat" BASE "${CMAKE_CURRENT_SOURCE_DIR}/resources"
        FILES resources/chat-words.txt resources/chat-phrases.txt resources/chat-expressions.txt)
    if(EXISTS "${KSANA_JIEBA_DIR}/include/cppjieba/MixSegment.hpp")
        target_include_directories(${target} SYSTEM PRIVATE "${KSANA_JIEBA_DIR}/include")
        target_compile_definitions(${target} PRIVATE KSANA_WITH_CPPJIEBA=1)
        qt_add_resources(${target} "${target}_jieba" PREFIX "/chat" BASE "${KSANA_JIEBA_DIR}"
            FILES "${KSANA_JIEBA_DIR}/dict/jieba.dict.utf8" "${KSANA_JIEBA_DIR}/dict/hmm_model.utf8"
                  "${KSANA_JIEBA_DIR}/LICENSE.cppjieba" "${KSANA_JIEBA_DIR}/LICENSE.limonp"
                  "${KSANA_JIEBA_DIR}/LICENSE.jieba")
    else()
        message(STATUS "cppjieba unavailable: using system segmentation with the chat lexicon")
    endif()
endfunction()

qt_add_executable(ksana-ui main.cpp ${KSANA_UI_SOURCES})
ksana_chat_resources(ksana-ui)

set_source_files_properties(ui/qml/main.qml PROPERTIES
    QT_RESOURCE_ALIAS main.qml
)

qt_add_qml_module(ksana-ui
    URI "com.ksana.app"
    VERSION 1.0
    RESOURCE_PREFIX /
    IMPORTS
        Ksana
    QML_FILES
        ui/qml/main.qml
)

add_subdirectory(ui/qml/Ksana)

file(GLOB KSANA_UI_ICONS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/*.svg")

qt_add_resources(ksana-ui "icons" PREFIX "/icons"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons" FILES ${KSANA_UI_ICONS})

target_include_directories(ksana-ui PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
)

target_link_libraries(ksana-ui PRIVATE
    ksana
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::Qml
    Qt6::QuickControls2
    Qt6::Concurrent ${KSANA_ANALYSIS_LIBS}
    ksana_qml_module
    ksana_qml_moduleplugin
)

target_compile_definitions(ksana-ui PRIVATE
    KSANA_VERSION="${PROJECT_VERSION}"
)

if(BUILD_TESTING)
    find_package(Qt6Test QUIET)
    if(TARGET Qt6::Test)
        add_executable(account_switch_tests tests/account_switch_tests.cpp ${KSANA_UI_SOURCES})
        ksana_chat_resources(account_switch_tests)
        qt_add_resources(account_switch_tests "test_icons" PREFIX "/icons"
            BASE "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons" FILES ${KSANA_UI_ICONS})
        target_include_directories(account_switch_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        target_link_libraries(account_switch_tests PRIVATE ksana Qt6::Test Qt6::Quick Qt6::QuickControls2
            Qt6::Concurrent ${KSANA_ANALYSIS_LIBS} ksana_qml_module ksana_qml_moduleplugin)
        target_compile_definitions(account_switch_tests PRIVATE KSANA_VERSION="${PROJECT_VERSION}")
        add_dependencies(account_switch_tests ksana-ui)
        if(WIN32)
            add_custom_command(TARGET account_switch_tests POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:Qt6::Test>" "$<TARGET_FILE_DIR:account_switch_tests>")
        endif()
        add_test(NAME account_switch_tests COMMAND account_switch_tests -o -,txt)
        set_tests_properties(account_switch_tests PROPERTIES
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_PLUGIN_PATH=$<TARGET_FILE_DIR:Qt6::Core>/../plugins")
    endif()
endif()

if(WIN32)
    target_sources(ksana-ui PRIVATE resources/ksana.rc)
    set_target_properties(ksana-ui PROPERTIES
        WIN32_EXECUTABLE $<$<CONFIG:Release>:TRUE>
    )

    add_custom_command(TARGET ksana-ui POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_RUNTIME_DLLS:ksana-ui>
            $<TARGET_FILE_DIR:ksana-ui>
        COMMAND_EXPAND_LISTS
    )

    set(_ksana_ui_extra_runtime_dlls)
    if(OPENSSL_ROOT_DIR)
        file(TO_CMAKE_PATH "${OPENSSL_ROOT_DIR}" _ksana_ui_openssl_root_dir)
        file(GLOB _ksana_ui_openssl_runtime_dlls CONFIGURE_DEPENDS
            "${_ksana_ui_openssl_root_dir}/bin/libcrypto*.dll"
        )
        list(APPEND _ksana_ui_extra_runtime_dlls ${_ksana_ui_openssl_runtime_dlls})
    endif()

    if(SQLite3_LIBRARY)
        get_filename_component(_ksana_ui_sqlite_library_dir "${SQLite3_LIBRARY}" DIRECTORY)
        set(_ksana_ui_sqlite_runtime_candidates
            "${_ksana_ui_sqlite_library_dir}/../bin/sqlite3.dll"
            "${_ksana_ui_sqlite_library_dir}/../../bin/sqlite3.dll"
        )
        foreach(_ksana_ui_sqlite_runtime IN LISTS _ksana_ui_sqlite_runtime_candidates)
            if(EXISTS "${_ksana_ui_sqlite_runtime}")
                list(APPEND _ksana_ui_extra_runtime_dlls "${_ksana_ui_sqlite_runtime}")
            endif()
        endforeach()
    endif()

    if(_ksana_ui_extra_runtime_dlls)
        add_custom_command(TARGET ksana-ui POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${_ksana_ui_extra_runtime_dlls}
                $<TARGET_FILE_DIR:ksana-ui>
            COMMAND_EXPAND_LISTS
        )
    endif()

    if(SQLite3_LIBRARY AND NOT _ksana_ui_extra_runtime_dlls)
        message(WARNING "SQLite runtime DLL was not found next to SQLite3_LIBRARY; ksana-ui may require sqlite3.dll at runtime.")
    endif()

    if(OPENSSL_ROOT_DIR AND NOT _ksana_ui_openssl_runtime_dlls)
        message(WARNING "OpenSSL runtime DLL was not found under OPENSSL_ROOT_DIR/bin; ksana-ui may require libcrypto at runtime.")
    endif()

    if(NOT OPENSSL_ROOT_DIR)
        get_filename_component(_ksana_ui_openssl_include_parent "${OPENSSL_INCLUDE_DIR}" DIRECTORY)
        file(GLOB _ksana_ui_openssl_runtime_dlls CONFIGURE_DEPENDS
            "${_ksana_ui_openssl_include_parent}/bin/libcrypto*.dll"
        )
        if(_ksana_ui_openssl_runtime_dlls)
            add_custom_command(TARGET ksana-ui POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    ${_ksana_ui_openssl_runtime_dlls}
                    $<TARGET_FILE_DIR:ksana-ui>
                COMMAND_EXPAND_LISTS
            )
        endif()
    endif()

    option(KSANA_UI_DEPLOY_QT_RUNTIME "Run windeployqt after building ksana-ui" ON)
    if(KSANA_UI_DEPLOY_QT_RUNTIME)
        get_target_property(_qt_qmake_executable Qt6::qmake IMPORTED_LOCATION)
        get_filename_component(_qt_bin_dir "${_qt_qmake_executable}" DIRECTORY)
        find_program(KSANA_WINDEPLOYQT_EXECUTABLE
            NAMES windeployqt
            HINTS "${_qt_bin_dir}"
        )
        if(KSANA_WINDEPLOYQT_EXECUTABLE)
            add_custom_command(TARGET ksana-ui POST_BUILD
                COMMAND "${KSANA_WINDEPLOYQT_EXECUTABLE}"
                    --no-translations
                    --no-system-d3d-compiler
                    --no-opengl-sw
                    $<$<CONFIG:Debug>:--debug>
                    $<$<NOT:$<CONFIG:Debug>>:--release>
                    --qmldir "${CMAKE_CURRENT_SOURCE_DIR}/ui/qml"
                    "$<TARGET_FILE:ksana-ui>"
                COMMENT "Deploying Qt runtime plugins for ksana-ui"
            )
        endif()
    endif()
endif()
