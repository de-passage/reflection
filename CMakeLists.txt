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

set(EXAMPLE_DIR ${CMAKE_CURRENT_LIST_DIR}/examples)
macro(add_example NAME)

  add_executable(${NAME} ${EXAMPLE_DIR}/${NAME}.cpp)
  target_link_libraries(${NAME} PUBLIC core)

  target_compile_options(${NAME} PRIVATE -Wall -Wextra -freflection)
endmacro()

add_example(struct_of_arrays)
add_example(universal_formatter)
add_example(annotations)
add_example(json)
add_example(member_functions)
