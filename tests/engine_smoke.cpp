#include "engine.h"
#include <cuda_runtime_api.h>
#include <iostream>
#include <stdexcept>
#include <string_view>

int main(int argc, char** argv)
{
  if (argc == 2 && std::string_view(argv[1]) == "--invalid-device") {
    try {
      magatama::MagEngine engine(-1);
    } catch (const std::runtime_error&) {
      return 0;
    }
    std::cerr << "Engine accepted device -1\n";
    return 1;
  }

  int count = 0;
  const auto status = cudaGetDeviceCount(&count);
  if (status == cudaErrorNoDevice || status == cudaErrorInsufficientDriver ||
      (status == cudaSuccess && count == 0)) {
    std::cerr << "No usable CUDA device for engine initialization\n";
    return 77;
  }
  if (status != cudaSuccess) {
    std::cerr << cudaGetErrorString(status) << '\n';
    return 1;
  }
  magatama::MagEngine engine;
}
