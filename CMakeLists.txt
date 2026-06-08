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
