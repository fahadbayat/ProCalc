cmake_minimum_required(VERSION 3.16)
project(procalc VERSION 0.8.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(procalc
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
)

target_include_directories(procalc PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(procalc PRIVATE Qt6::Widgets)