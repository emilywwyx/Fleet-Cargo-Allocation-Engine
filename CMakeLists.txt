cmake_minimum_required(VERSION 3.16)
project(FleetCargoAllocationEngine VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(fleet_engine
  src/cargo.cpp
  src/fleet.cpp
  src/ship.cpp
  src/utils.cpp
)

target_include_directories(fleet_engine PUBLIC include)
target_compile_options(fleet_engine PRIVATE -Wall -Wextra -Wpedantic)

add_executable(fleet_allocator src/main.cpp)
target_link_libraries(fleet_allocator PRIVATE fleet_engine)

add_executable(smoke_test tests/smoke_test.cpp)
target_link_libraries(smoke_test PRIVATE fleet_engine)
