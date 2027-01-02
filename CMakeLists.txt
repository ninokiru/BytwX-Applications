cmake_minimum_required(VERSION 3.28)
project(BytwXApplications VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Qml Quick QuickControls2 QuickEffects QuickTest Test DBus LinguistTools)

qt_standard_project_setup()

# ---------------------------------------------------------------------------
# i18n: lupdate/lrelease integration (source language = English, targets = vi_VN + others)
# ---------------------------------------------------------------------------
set(BYTWX_I18N_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/apps")
set(BYTWX_I18N_TS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/i18n")
set(BYTWX_I18N_LANGS "vi_VN")  # Add more: de_DE fr_FR zh_CN ...

# Collect all QML + C++ sources for lupdate (each app has its own sources)
file(GLOB_RECURSE BYTWX_QML_SOURCES
    "${BYTWX_I18N_SOURCE_DIR}/*/*.qml"
)
file(GLOB_RECURSE BYTWX_CPP_SOURCES
    "${BYTWX_I18N_SOURCE_DIR}/*/*.cpp"
    "${BYTWX_I18N_SOURCE_DIR}/*/*.h"
)

# lupdate/lrelease: Qt6LinguistTools provides them; find_program covers minimal installs.
# CI installs qt6-tools-dev-tools (binaries live in /usr/lib/qt6/bin, on PATH via GITHUB_PATH).
find_program(QT6_LUPDATE_BIN lupdate HINTS /usr/lib/qt6/bin)
find_program(QT6_LRELEASE_BIN lrelease HINTS /usr/lib/qt6/bin)
set(BYTWX_LUPDATE "${Qt6_LUPDATE_EXECUTABLE}")
if(NOT BYTWX_LUPDATE)
    set(BYTWX_LUPDATE "${QT6_LUPDATE_BIN}")
endif()
set(BYTWX_LRELEASE "${Qt6_LRELEASE_EXECUTABLE}")
if(NOT BYTWX_LRELEASE)
    set(BYTWX_LRELEASE "${QT6_LRELEASE_BIN}")
endif()

# lupdate target
add_custom_target(bytwx-i18n-update
    COMMAND ${BYTWX_LUPDATE}
        ${BYTWX_QML_SOURCES} ${BYTWX_CPP_SOURCES}
        -ts ${BYTWX_I18N_TS_DIR}/bytwx_${BYTWX_I18N_LANGS}.ts
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Updating translation files (lupdate)"
)

# lrelease target
add_custom_target(bytwx-i18n-release
    COMMAND ${BYTWX_LRELEASE}
        ${BYTWX_I18N_TS_DIR}/bytwx_${BYTWX_I18N_LANGS}.ts
        -qm ${CMAKE_CURRENT_BINARY_DIR}/i18n/bytwx_${BYTWX_I18N_LANGS}.qm
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Releasing translation files (lrelease)"
)

# Install .qm files
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/i18n/bytwx_${BYTWX_I18N_LANGS}.qm
    DESTINATION ${CMAKE_INSTALL_DATADIR}/bytwx/i18n
    COMPONENT translations
)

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
add_subdirectory(apps/files/tests)
add_subdirectory(apps/archivemanager/tests)
add_subdirectory(apps/settings/tests)
add_subdirectory(apps/terminal/tests)
add_subdirectory(apps/softwarecenter/tests)
add_subdirectory(apps/mediacontrols/tests)
