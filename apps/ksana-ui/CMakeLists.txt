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

qt_add_executable(ksana-ui
    main.cpp
    core/AppInitializer.cpp
    core/AppInitializer.h
    core/ApplicationController.cpp
    core/ApplicationController.h
    core/WindowChrome.cpp
    core/WindowChrome.h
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
    service/UiPaths.cpp
    service/UiPaths.h
    service/WorkflowRoles.cpp
    service/WorkflowRoles.h
)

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

qt_add_resources(ksana-ui "icons"
    PREFIX "/icons"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons"
    FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/activity.svg"
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/archive.svg"
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/database.svg"
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/folder-open.svg"
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/image.svg"
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/message.svg"
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/minus.svg"
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/moments.svg"
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/nav-activity.svg"
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/nav-brand.svg"
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/nav-chevron-right.svg"
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/nav-chevron-up.svg"
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/nav-message.svg"
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/nav-moments.svg"
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/nav-settings.svg"
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/nav-shield.svg"
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/refresh.svg"
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/settings.svg"
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/shield.svg"
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/x.svg"
)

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
    Qt6::Concurrent
    ksana_qml_module
    ksana_qml_moduleplugin
)

target_compile_definitions(ksana-ui PRIVATE
    KSANA_VERSION="${PROJECT_VERSION}"
)

if(WIN32)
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
