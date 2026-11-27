cmake_minimum_required(VERSION 3.17)

project(server_bin VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(SERVER_BUILD_TESTS "Build server unit tests" ON)

add_subdirectory(src)
if(SERVER_BUILD_TESTS)
  enable_testing()
  add_subdirectory(unit_test)
endif()