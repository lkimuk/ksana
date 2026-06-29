file(GLOB_RECURSE QML_FILES CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} *.qml)

qt_add_library(ksana_qml_module STATIC)
qt_add_qml_module(ksana_qml_module
    URI "Ksana"
    VERSION 1.0
    RESOURCE_PREFIX /
    QML_FILES
        ${QML_FILES}
)
