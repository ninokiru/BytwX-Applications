cmake_minimum_required(VERSION 3.28)
project(BytwXApplications VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Qml Quick QuickControls2 QuickEffects QuickTest Test DBus)

qt_standard_project_setup()

# Design-System consumed as a tagged release (ARCHITECTURE.md §4.3).
add_subdirectory(external/BytwX-Design-System)

# Shared helper: registers bundled fonts + links the QML module plugins.
function(bytwx_app target)
    cmake_parse_arguments(ARG "" "" "SOURCES;QML_FILES" ${ARGN})
    qt_add_executable(${target} ${ARG_SOURCES})
    qt_add_qml_module(${target}
        URI BytwX.${target}
        VERSION 1.0
        QML_FILES ${ARG_QML_FILES}
    )
    target_link_libraries(${target} PRIVATE
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::DBus
        bytwx-coreplugin
        bytwx-primitivesplugin
        bytwx-controlsplugin
        bytwx-fonts
    )
endfunction()

# --- M5.x applications ------------------------------------------------------
option(BYTWX_BUILD_APPS "Build the BytwX application suite" ON)

if(BYTWX_BUILD_APPS)
    add_subdirectory(apps/calculator)
    add_subdirectory(apps/texteditor)
    add_subdirectory(apps/terminal)
    add_subdirectory(apps/systemmonitor)
    add_subdirectory(apps/files)
    add_subdirectory(apps/settings)
    add_subdirectory(apps/screenshot)
    add_subdirectory(apps/archivemanager)
    add_subdirectory(apps/softwarecenter)
    add_subdirectory(apps/mediacontrols)
endif()

# --- Unit tests (M7.1) -------------------------------------------------------
enable_testing()
add_subdirectory(apps/calculator/tests)
add_subdirectory(apps/systemmonitor/tests)
