cmake_minimum_required(VERSION 3.15)
project(bench-rcost-ctr VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

add_library(bench-rcost-ctr STATIC
  src/fib_recursive.cpp
  src/fib_memoized.cpp
  src/fib_tabulated.cpp
)
set(BENCHLIB_BUILD_TESTING OFF CACHE BOOL "" FORCE)
add_subdirectory(external/bench-lib)
add_subdirectory(external/sdsl)

target_include_directories(bench-rcost-ctr PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include
  ${CMAKE_BINARY_DIR}/external/sdsl/include
  ${CMAKE_BINARY_DIR}/external/sdsl/external/libdivsufsort/include
)

target_link_libraries(bench-rcost-ctr PUBLIC sdsl divsufsort divsufsort64)

option(BUILD_TESTING "Build tests" ON)
if(BUILD_TESTING)
  enable_testing()
  add_subdirectory(tests)
endif()

option(BUILD_BENCHMARKS "Build benchmarks" ON)
if(BUILD_BENCHMARKS)
  add_subdirectory(benchmarks)
endif()

target_compile_options(bench-rcost-ctr PRIVATE -O3)
