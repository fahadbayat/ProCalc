cmake_minimum_required(VERSION 3.16)
project(procalc VERSION 1.0.3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(PROCALC_BUILD_GUI "Build Qt6 GUI application" ON)
option(PROCALC_BUILD_TESTS "Build unit tests" ON)

add_library(procalc_core STATIC
    core/Engine.cpp
    core/Engine.hpp
    core/ProgrammerEngine.cpp
    core/ProgrammerEngine.hpp
    core/MatrixEngine.cpp
    core/MatrixEngine.hpp
    core/ComplexEngine.cpp
    core/ComplexEngine.hpp
    core/UnitConverter.cpp
    core/UnitConverter.hpp
)

target_include_directories(procalc_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

if(PROCALC_BUILD_GUI)
    find_package(Qt6 REQUIRED COMPONENTS Widgets)

    add_executable(procalc
        ui/MainWindow.cpp
        ui/MainWindow.hpp
        ui/ProgrammerWidget.cpp
        ui/ProgrammerWidget.hpp
        ui/MatrixWidget.cpp
        ui/MatrixWidget.hpp
        ui/ComplexWidget.cpp
        ui/ComplexWidget.hpp
        ui/GraphWidget.cpp
        ui/GraphWidget.hpp
        ui/UnitConverterWidget.cpp
        ui/UnitConverterWidget.hpp
        ui/main.cpp
        resources/resources.qrc
    )

    if(WIN32)
        target_sources(procalc PRIVATE resources/procalc.rc)
    endif()

    set_target_properties(procalc PROPERTIES
        AUTOMOC ON
        AUTORCC ON
        WIN32_EXECUTABLE TRUE
    )

    if(MSVC)
        target_link_options(procalc PRIVATE "/ENTRY:mainCRTStartup")
    endif()

    target_include_directories(procalc PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(procalc PRIVATE procalc_core Qt6::Widgets)
endif()

if(PROCALC_BUILD_TESTS)
    enable_testing()

    add_executable(procalc_tests
        tests/test_engines.cpp
    )

    target_link_libraries(procalc_tests PRIVATE procalc_core)
    add_test(NAME procalc_unit_tests COMMAND procalc_tests)
endif()