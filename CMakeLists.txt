cmake_minimum_required(VERSION 3.16)

project(DivineMap VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC_SEARCH_PATHS ${CMAKE_CURRENT_SOURCE_DIR}/ui)

find_package(Qt5 5.15 REQUIRED COMPONENTS
    Core
    Widgets
    WebEngineWidgets
    WebChannel
    Sql
    Network
    Test
)

add_library(DivineMapCore STATIC
    src/core/Database.cpp
    src/core/Database.h
    src/core/Logger.cpp
    src/core/Logger.h
    src/core/Settings.cpp
    src/core/Settings.h
    src/map/MapBridge.cpp
    src/map/MapBridge.h
    src/models/PlaceModels.cpp
    src/models/PlaceModels.h
    src/repositories/PlaceRepository.cpp
    src/repositories/PlaceRepository.h
    src/services/AmapServiceClient.cpp
    src/services/AmapServiceClient.h
    src/services/ExportService.cpp
    src/services/ExportService.h
    src/services/PlaceValidator.cpp
    src/services/PlaceValidator.h
)

target_include_directories(DivineMapCore
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(DivineMapCore
    PUBLIC
        Qt5::Core
        Qt5::Sql
        Qt5::Network
        Qt5::WebChannel
)

add_executable(DivineMap WIN32
    src/main.cpp
    src/ui/CategoryManagerDialog.cpp
    src/ui/CategoryManagerDialog.h
    src/ui/LibraryManagerDialog.cpp
    src/ui/LibraryManagerDialog.h
    src/ui/MainWindow.cpp
    src/ui/MainWindow.h
    src/ui/SettingsDialog.cpp
    src/ui/SettingsDialog.h
    ui/CategoryManagerDialog.ui
    ui/LibraryManagerDialog.ui
    ui/MainWindow.ui
    ui/SettingsDialog.ui
    resources/resources.qrc
)

target_link_libraries(DivineMap
    PRIVATE
        DivineMapCore
        Qt5::Widgets
        Qt5::WebEngineWidgets
        Qt5::WebChannel
)

set_target_properties(DivineMap PROPERTIES
    OUTPUT_NAME DivineMap
)

if(WIN32)
    get_filename_component(QT_ROOT_DIR "${Qt5_DIR}/../../.." ABSOLUTE)
    find_program(WINDEPLOYQT_EXECUTABLE
        NAMES windeployqt windeployqt.exe
        HINTS "${QT_ROOT_DIR}/bin"
    )
    find_program(MAKENSIS_EXECUTABLE
        NAMES makensis makensis.exe
        HINTS
            "C:/Program Files (x86)/NSIS"
            "C:/Program Files/NSIS"
    )

    if(NOT WINDEPLOYQT_EXECUTABLE)
        message(WARNING "windeployqt was not found. The PACKAGE target will fail until Qt deployment tools are available.")
    endif()
    if(NOT MAKENSIS_EXECUTABLE)
        message(WARNING "makensis was not found. Install NSIS or add makensis.exe to PATH before building the PACKAGE target.")
    endif()

    set(DIVINEMAP_PACKAGE_STAGE_DIR "${CMAKE_BINARY_DIR}/package/$<CONFIG>/stage")
    set(DIVINEMAP_PACKAGE_OUTPUT_DIR "${CMAKE_BINARY_DIR}")

    add_custom_target(PACKAGE
        COMMAND "${CMAKE_COMMAND}"
            "-DDIVINEMAP_STAGE_DIR=${DIVINEMAP_PACKAGE_STAGE_DIR}"
            "-DDIVINEMAP_OUTPUT_DIR=${DIVINEMAP_PACKAGE_OUTPUT_DIR}"
            "-DDIVINEMAP_SOURCE_EXE=$<TARGET_FILE:DivineMap>"
            "-DDIVINEMAP_WINDEPLOYQT=${WINDEPLOYQT_EXECUTABLE}"
            "-DDIVINEMAP_MAKENSIS=${MAKENSIS_EXECUTABLE}"
            "-DDIVINEMAP_NSIS_SCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/cmake/DivineMapInstaller.nsi"
            "-DDIVINEMAP_VERSION=${PROJECT_VERSION}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/PackageDivineMap.cmake"
        DEPENDS DivineMap
        BYPRODUCTS "${CMAKE_BINARY_DIR}/DivineMap-${PROJECT_VERSION}-Setup.exe"
        COMMENT "Building DivineMap NSIS installer"
        VERBATIM
        USES_TERMINAL
    )
endif()

enable_testing()

function(add_divinemap_test target source)
    add_executable(${target} ${source})
    target_link_libraries(${target}
        PRIVATE
            DivineMapCore
            Qt5::Test
    )
    add_test(NAME ${target} COMMAND ${target})
endfunction()

add_divinemap_test(test_settings tests/test_settings.cpp)
add_divinemap_test(test_database tests/test_database.cpp)
add_divinemap_test(test_repository tests/test_repository.cpp)
add_divinemap_test(test_validation tests/test_validation.cpp)
add_divinemap_test(test_export tests/test_export.cpp)
