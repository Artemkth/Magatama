include(GenerateExportHeader)
add_library(magatama
  engine_init.cu
)

generate_export_header(magatama)
target_include_directories(magatama PUBLIC
  "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>"
  "$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>"
)
target_link_libraries(magatama PRIVATE CUDA::cudart spdlog::spdlog)
if(NOT BUILD_SHARED_LIBS)
  target_compile_definitions(magatama PUBLIC MAGATAMA_STATIC_DEFINE)
endif()
