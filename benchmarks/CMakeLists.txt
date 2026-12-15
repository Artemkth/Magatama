include(FetchContent)

find_package(fmt REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(nvbench CONFIG QUIET)

set(MAGATAMA_PROFILE_GPU 0 CACHE STRING
  "CUDA device ID to use for strategy profiling and benchmarking")

if(NOT MAGATAMA_PROFILE_GPU MATCHES "^[0-9]+$")
  message(FATAL_ERROR
    "MAGATAMA_PROFILE_GPU must be a non-negative integer")
endif()

if(NOT TARGET nvbench::main)
  include(FetchContent)
  FetchContent_Declare(
    nvbench
    GIT_REPOSITORY https://github.com/NVIDIA/nvbench.git
    GIT_TAG        main
    GIT_SHALLOW    TRUE
  )

  FetchContent_MakeAvailable(nvbench)
endif()

add_custom_target(magatama_profile)
file(MAKE_DIRECTORY
  "${CMAKE_CURRENT_BINARY_DIR}/results"
)

if(MAGATAMA_BUILD_STRATEGY_PROFILING)
  add_subdirectory(strategy_profiling)
endif()
