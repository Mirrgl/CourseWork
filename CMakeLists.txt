cmake_minimum_required(VERSION 3.16)
project(FireEvacuationSim)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 COMPONENTS Core Widgets)
set(QT_VERSION_MAJOR 6)

add_library(sim_core
    src/Grid.cpp
    src/FireSystem.cpp
    src/SmokeSystem.cpp
    src/Extinguishing.cpp
    src/Person.cpp
    src/Behavior.cpp
    src/Pathfinder.cpp
    src/Simulation.cpp
    src/Config.cpp
    src/ScenarioIO.cpp
    src/EnvironmentSystem.cpp
)

target_include_directories(sim_core PUBLIC include)

set(QT_HEADERS
    include/MainWindow.hpp
    include/SimulationWidget.hpp
    include/ConfigDialog.hpp
)

set(QT_SOURCES
    src/main_qt.cpp
    src/MainWindow.cpp
    src/SimulationWidget.cpp
    src/ConfigDialog.cpp
)

add_executable(fire_sim_qt
    ${QT_SOURCES}
    ${QT_HEADERS}
    resources/resources.qrc
)

target_include_directories(fire_sim_qt PRIVATE include)
target_link_libraries(fire_sim_qt
    PRIVATE
        sim_core
        Qt6::Core
        Qt6::Widgets
)
