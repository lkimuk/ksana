cmake_minimum_required(VERSION 3.21)

file(READ "${CMAKE_SOURCE_DIR}/VERSION" PROJECT_VERSION_CONTENT)
string(STRIP "${PROJECT_VERSION_CONTENT}" PROJECT_VERSION)
project(ksana VERSION ${PROJECT_VERSION} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if (MSVC)
    add_compile_options(/Zc:__cplusplus /permissive-)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-pedantic)
endif()

include(CTest)

add_subdirectory(src)
add_subdirectory(examples)

option(KSANA_BUILD_WEIXIN_BRIDGE "Build the opt-in experimental Weixin message bridge" OFF)
if(KSANA_BUILD_WEIXIN_BRIDGE)
    add_subdirectory(experiments/weixin-bridge)
endif()

option(KSANA_BUILD_UI "Build the Qt/QML desktop UI" ON)
if(KSANA_BUILD_UI)
    add_subdirectory(apps/ksana-ui)
endif()

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
