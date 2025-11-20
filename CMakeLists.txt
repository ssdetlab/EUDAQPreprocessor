cmake_minimum_required(VERSION 3.14)

project(DataPreprocessing LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_FLAGS "-Wl,--no-as-needed")

find_package(
  eudaq
  2.5.2
  COMPONENTS
  stave
  detector_event
  REQUIRED
)
include(${eudaq_DIR}/eudaqStaveConfig.cmake)

find_package(
    ROOT 
    COMPONENTS 
    Core
    Hist
    HistPainter
    RIO 
    Tree
    Physics
    REQUIRED
)

# Dictionary for the sim data
add_library(DetEventClusteredDict SHARED)
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/include/Types
)
ROOT_GENERATE_DICTIONARY(
    G__DetEventClusteredDict 
    ./include/Types/DetectorEvent.hpp
    MODULE 
    DetEventClusteredDict 
    LINKDEF 
    ./include/Types/LinkDef.hpp
)
target_link_libraries(
    DetEventClusteredDict
    PRIVATE 
    ROOT::RIO
    ROOT::Physics
    ROOT::GeomPainter
    eudaq::stave
    eudaq::detector_event
)

add_executable(
    dataPreprocessing 
    main.cpp
)

target_include_directories(
    dataPreprocessing
    PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    ${EUDAQ_INCLUDE_DIRS}/../user/stave/module/inc
    ${EUDAQ_INCLUDE_DIRS}/../user/stave/hardware/inc
 )

add_subdirectory(src/Analysis)

target_link_libraries(
    dataPreprocessing
    PUBLIC
    ROOT::Core
    ROOT::Hist
    ROOT::HistPainter
    ROOT::RIO
    ROOT::Tree
    ROOT::Physics
    eudaq::stave
    eudaq::detector_event
    DetEventClusteredDict 
)
