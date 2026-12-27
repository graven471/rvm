cmake_minimum_required(VERSION 3.24)
project(rvm VERSION 0.1.0 LANGUAGES CXX)

option(RVM_TESTS "Build Catch2 tests" OFF)
option(RVM_BENCHMARKS "Build Google Benchmark suite" OFF)
option(RVM_SANITIZE "Enable ASan and UBSan" OFF)

set(CMAKE_CXX_EXTENSIONS OFF)

find_program(CCACHE_PROGRAM ccache)
if(CCACHE_PROGRAM AND NOT DEFINED CMAKE_CXX_COMPILER_LAUNCHER)
  set(CMAKE_CXX_COMPILER_LAUNCHER "${CCACHE_PROGRAM}")
endif()

add_library(rvm_core STATIC
    src/core.cpp
    src/elf/rivendell.cpp
)
target_include_directories(rvm_core PUBLIC src)
target_include_directories(rvm_core PUBLIC external/pfr/include)
target_compile_features(rvm_core PUBLIC cxx_std_23)

function(rvm_target name)
  set_target_properties(${name} PROPERTIES CXX_EXTENSIONS OFF)
  target_compile_options(${name} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
  target_link_options(${name} PRIVATE -fuse-ld=lld)
  if(RVM_SANITIZE)
    target_compile_options(${name} PRIVATE -fsanitize=address,undefined
            -fno-omit-frame-pointer -fno-sanitize-recover=all)
    target_link_options(${name} PRIVATE -fsanitize=address,undefined)
  endif()
endfunction()

rvm_target(rvm_core)
add_executable(rvm src/main.cpp)
target_link_libraries(rvm PRIVATE rvm_core)
rvm_target(rvm)
enable_testing()
add_test(NAME smoke COMMAND rvm)
set_tests_properties(smoke PROPERTIES PASS_REGULAR_EXPRESSION "rvm starter")

include(FetchContent)
set(FETCHCONTENT_QUIET OFF)
if(RVM_TESTS)
  FetchContent_Declare(Catch2
        URL https://codeload.github.com/catchorg/Catch2/tar.gz/refs/tags/v3.8.1
        URL_HASH SHA256=18b3f70ac80fccc340d8c6ff0f339b2ae64944782f8d2fca2bd705cf47cadb79
        GIT_PROGRESS TRUE)
  FetchContent_MakeAvailable(Catch2)
  add_executable(rvm_tests
      tests/elf.cpp
  )
  target_link_libraries(rvm_tests PRIVATE rvm_core Catch2::Catch2WithMain)
  target_compile_options(rvm_tests PRIVATE -Wno-c2y-extensions)
  rvm_target(rvm_tests)
  include("${catch2_SOURCE_DIR}/extras/Catch.cmake")
  catch_discover_tests(rvm_tests)
endif()

if(RVM_BENCHMARKS)
  set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
  set(BENCHMARK_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(benchmark
        URL https://codeload.github.com/google/benchmark/tar.gz/refs/tags/v1.9.1
        URL_HASH SHA256=32131c08ee31eeff2c8968d7e874f3cb648034377dfc32a4c377fa8796d84981)
  FetchContent_MakeAvailable(benchmark)

  if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    target_compile_options(benchmark PRIVATE -Wno-c2y-extensions)
    target_compile_options(benchmark_main PRIVATE -Wno-c2y-extensions)
  endif()

  add_executable(rvm_bench benchmarks/core.cpp)
  target_link_libraries(rvm_bench PRIVATE rvm_core benchmark::benchmark_main)
  rvm_target(rvm_bench)
endif()
