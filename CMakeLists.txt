cmake_minimum_required(VERSION 3.23)

project(dcc-printer-plugin LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS
    Core
    Gui
    Qml
    Quick
    DBus
    LinguistTools
)
find_package(DdeControlCenter REQUIRED)
find_package(Dtk6 REQUIRED COMPONENTS Core Gui)
find_package(Cups REQUIRED)

qt_standard_project_setup()

include(GNUInstallDirs)

set(PLUGIN_NAME "printer")

file(GLOB_RECURSE PLUGIN_SRCS
    "src/*.cpp"
    "src/*.h"
)

add_library(${PLUGIN_NAME} MODULE
    ${PLUGIN_SRCS}
)

target_include_directories(${PLUGIN_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# cupsGetPPD()/ppdOpenFile() are deprecated since CUPS 1.6 but are still the
# simplest way to read the option tree of an existing queue.  The replacement
# (cupsCopyDestInfo) is significantly larger for this use case.
target_compile_options(${PLUGIN_NAME} PRIVATE
    -Wno-deprecated-declarations
)

target_link_libraries(${PLUGIN_NAME} PRIVATE
    Dde::Control-Center
    Dtk6::Gui
    Qt6::Core
    Qt6::Gui
    Qt6::DBus
    Cups::Cups
)

dcc_install_plugin(NAME ${PLUGIN_NAME} TARGET ${PLUGIN_NAME})

# DCC's helper falls back to a long list of locales when no .ts file matches.
# This project only ships zh_CN for now, so build and install exactly that
# catalogue instead of installing a pile of empty .qm files.
file(GLOB_RECURSE PLUGIN_QML_FILES "qml/*.qml" "qml/*.js")
file(GLOB_RECURSE PLUGIN_TRANSLATION_SOURCES "src/*.cpp" "src/*.h")
set(PLUGIN_TS_FILES "${CMAKE_CURRENT_SOURCE_DIR}/translations/printer_zh_CN.ts")
add_custom_target(${PLUGIN_NAME}_translation ALL SOURCES ${PLUGIN_TS_FILES})
qt_add_translations(${PLUGIN_NAME}_translation
    TS_FILES ${PLUGIN_TS_FILES}
    SOURCES ${PLUGIN_QML_FILES} ${PLUGIN_TRANSLATION_SOURCES}
    LUPDATE_OPTIONS -no-obsolete -no-ui-lines -locations none
    QM_FILES_OUTPUT_VARIABLE PLUGIN_QM_FILES
)
install(FILES ${PLUGIN_QM_FILES}
    DESTINATION ${DDE_CONTROL_CENTER_TRANSLATION_INSTALL_DIR}
)
