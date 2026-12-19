cmake_minimum_required(VERSION 3.22)

project(pentobi CXX)
set(PENTOBI_VERSION_MAJOR 32)
set(PENTOBI_VERSION_MINOR 0)
set(PENTOBI_IS_RELEASE FALSE)
set(PENTOBI_VERSION ${PENTOBI_VERSION_MAJOR}.${PENTOBI_VERSION_MINOR})
if(NOT PENTOBI_IS_RELEASE)
    string(APPEND PENTOBI_VERSION "-dev")
endif()

include(GNUInstallDirs)

option(PENTOBI_BUILD_GUI "Build GUI" ON)
option(PENTOBI_BUILD_GTP "Build GTP interface" OFF)
option(PENTOBI_USE_QAPPLICATION "Use QApplication (for native file dialogs with KDE theme plugin)" OFF)
option(BUILD_TESTING "Build tests" OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  message(STATUS "No build type selected, default to Release")
  set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(BUILD_TESTING)
  enable_testing()
endif()

if(UNIX)
  add_custom_target(dist
    COMMAND git diff --quiet
    COMMAND git diff --cached --quiet
    COMMAND git archive --prefix=pentobi-${PENTOBI_VERSION}/ HEAD
    | xz -e > ${CMAKE_BINARY_DIR}/pentobi-${PENTOBI_VERSION}.tar.xz
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
endif()

find_package(Threads)
add_subdirectory(libboardgame_base)
add_subdirectory(libboardgame_mcts)
add_subdirectory(libpentobi_base)
add_subdirectory(libpentobi_mcts)
if(BUILD_TESTING)
    add_subdirectory(libboardgame_test)
endif()
if(PENTOBI_BUILD_GTP)
    add_subdirectory(libboardgame_gtp)
    add_subdirectory(libpentobi_gtp)
    add_subdirectory(pentobi_gtp)
    if(UNIX)
        add_subdirectory(twogtp)
    else()
        message(STATUS "Not building twogtp, needs POSIX")
    endif()
    add_subdirectory(learn_tool)
endif()
if(PENTOBI_BUILD_GUI)
    find_package(Gettext 0.23 REQUIRED)
    find_program(RSVG_CONVERT rsvg-convert REQUIRED)
    set(CMAKE_AUTORCC ON)
    find_package(Qt6 REQUIRED COMPONENTS
        Concurrent LinguistTools QuickControls2 Xml)
    if(ANDROID)
        find_package(Qt6 REQUIRED COMPONENTS CorePrivate)
    endif()
    if(PENTOBI_USE_QAPPLICATION)
        find_package(Qt6 REQUIRED COMPONENTS Widgets)
    endif()
    qt_standard_project_setup(
        REQUIRES 6.11
        I18N_SOURCE_LANGUAGE en_US
        I18N_TRANSLATED_LANGUAGES de es nb_NO vi fr ru zh_CN
    )
    add_subdirectory(pentobi)
endif()
