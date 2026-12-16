cmake_minimum_required(VERSION 3.30)

#versioning
project(Magatama VERSION 0.0.0 DESCRIPTION "Modern CUDA micromagnetics implementation" LANGUAGES CXX CUDA)
#currently pinned to release shipping mdspan
find_package(CUDAToolkit 12.2 REQUIRED)

#common software stack
find_package(CLI11 REQUIRED)
find_package(spdlog REQUIRED)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CUDA_STANDARD 20)
set(CMAKE_CUDA_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_subdirectory(engine)
include(CTest)
if(BUILD_TESTING)
  add_subdirectory(tests)
endif()

#options to enable benchmarks and profiling
option(MAGATAMA_BUILD_BENCHMARKS
  "Build Magatama benchmarks" OFF)
option(MAGATAMA_BUILD_STRATEGY_PROFILING
  "Build execution strategy benchmarks" ON)
if(MAGATAMA_BUILD_BENCHMARKS)
  add_subdirectory(benchmarks)
endif()
