include(GenerateExportHeader)
add_library(magatama
  engine_init.cu
  engine.h
  core/engine_config.h
  core/grid.h
  core/fd_derivative.h
)

generate_export_header(magatama)
target_include_directories(magatama PUBLIC
  "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>"
  "$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>"
)
target_link_libraries(magatama PUBLIC CUDA::cudart PRIVATE spdlog::spdlog)
if(NOT BUILD_SHARED_LIBS)
  target_compile_definitions(magatama PUBLIC MAGATAMA_STATIC_DEFINE)
endif()
