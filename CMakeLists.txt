cmake_minimum_required(VERSION 3.16)
project(GridPulse VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(GP_BUILD_GUI   "Build the Qt Widgets GUI (needs Qt5 or Qt6)" ON)
option(GP_BUILD_TESTS "Build the tests"                              ON)

if(MSVC)
  add_compile_options(/W4)
else()
  add_compile_options(-Wall -Wextra)
endif()

# ---------------------------------------------------------------- engine (NO Qt in here)
add_library(gridpulse_core STATIC
  src/core/Names.cpp
  src/core/Grid.cpp
  src/io/ConfigLoader.cpp
  src/algo/Connectivity.cpp
  src/algo/Routing.cpp
  src/algo/Allocator.cpp
  src/algo/Protection.cpp
  src/algo/FaultImpact.cpp
  src/algo/ReconnectPlan.cpp
  src/sim/Logger.cpp
  src/sim/Kpi.cpp
  src/sim/StorageManager.cpp
  src/sim/Restoration.cpp
  src/sim/N1Checker.cpp
  src/sim/Simulator.cpp
)
target_include_directories(gridpulse_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# ---------------------------------------------------------------- console app
add_executable(gridpulse_cli apps/cli/main.cpp)
target_link_libraries(gridpulse_cli PRIVATE gridpulse_core)

# ---------------------------------------------------------------- tests
if(GP_BUILD_TESTS)
  enable_testing()
  foreach(t test_ds test_structures test_connectivity test_allocator test_fault_impact test_restoration test_scenarios)
    add_executable(${t} tests/${t}.cpp)
    target_link_libraries(${t} PRIVATE gridpulse_core)
    target_compile_definitions(${t} PRIVATE GP_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
    add_test(NAME ${t} COMMAND ${t})
  endforeach()
endif()

# ---------------------------------------------------------------- Qt GUI
if(GP_BUILD_GUI)
  find_package(QT NAMES Qt6 Qt5 COMPONENTS Widgets QUIET)
  if(QT_FOUND)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)
    set(CMAKE_AUTOMOC ON)
    add_executable(gridpulse_gui
      gui/main_gui.cpp
      gui/Theme.h
      gui/MainWindow.h        gui/MainWindow.cpp
      gui/TopologyView.h      gui/TopologyView.cpp
      gui/KpiPanel.h          gui/KpiPanel.cpp
      gui/EventLogPanel.h     gui/EventLogPanel.cpp
      gui/ControlsPanel.h     gui/ControlsPanel.cpp
      gui/widgets/AlertPanel.h        gui/widgets/AlertPanel.cpp
      gui/widgets/LoadChartWidget.h   gui/widgets/LoadChartWidget.cpp
    )
    target_link_libraries(gridpulse_gui PRIVATE gridpulse_core Qt${QT_VERSION_MAJOR}::Widgets)
    target_include_directories(gridpulse_gui PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/gui)
    target_compile_definitions(gridpulse_gui PRIVATE GP_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
    if(WIN32)
      set_target_properties(gridpulse_gui PROPERTIES WIN32_EXECUTABLE ON)
    endif()
  else()
    message(WARNING "Qt not found -> GUI target skipped (the engine, CLI and tests still build).")
  endif()
endif()
