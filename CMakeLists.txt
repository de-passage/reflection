cmake_minimum_required(VERSION 4.3.3)

project(reflection)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(UTILITY_DIR ${CMAKE_CURRENT_LIST_DIR}/utility)

add_library(utility INTERFACE ${UTILITY_DIR}/utility.hpp)
target_include_directories(utility INTERFACE ${UTILITY_DIR})

set(SRC_DIR ${CMAKE_CURRENT_LIST_DIR}/src)
set(SRC struct_of_array.hpp)
list(TRANSFORM SRC PREPEND ${SRC_DIR})
add_library(core INTERFACE ${SRC}/)
target_link_libraries(core INTERFACE utility)
target_include_directories(core INTERFACE ${SRC_DIR})

add_executable(test ${CMAKE_CURRENT_LIST_DIR}/examples/struct_of_arrays.cpp)
target_link_libraries(test PUBLIC core)

target_compile_options(test PRIVATE -Wall -Wextra -freflection)
