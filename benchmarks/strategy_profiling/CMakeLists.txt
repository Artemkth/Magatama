function(magatama_add_strategy_benchmark name)
  add_executable(${name} ${ARGN})

  target_link_libraries(${name} PRIVATE nvbench::main nlohmann_json::nlohmann_json)

  add_custom_target(profile_${name}
    COMMAND $<TARGET_FILE:${name}> 
      --devices ${MAGATAMA_PROFILE_GPU} #this spelling is compatible with nvbench executables
      --json "${CMAKE_BINARY_DIR}/benchmarks/results/${name}.json"
    DEPENDS ${name}
    USES_TERMINAL
    VERBATIM
  )

  set_target_properties(${NAME} PROPERTIES
    CUDA_STANDARD 20
    CUDA_STANDARD_REQUIRED ON
  )

  add_dependencies(magatama_profile profile_${name})
endfunction()

magatama_add_strategy_benchmark(
  gpu_info
  gpu_info.cu
)
target_link_libraries(gpu_info PRIVATE nlohmann_json::nlohmann_json CLI11::CLI11 CUDA::cudart)
