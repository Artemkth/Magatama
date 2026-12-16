#include "engine.h"
#include <spdlog/spdlog.h>
#include <cuda_runtime.h>
#include <stdexcept>

namespace magatama
{
  MagEngine::MagEngine(int device_id): device_id_(device_id)
  {
    spdlog::info("Initializing a Magatama engine on GPU id {}", device_id_);
    if(auto err = cudaSetDevice(device_id); err != cudaSuccess)
    {
      const auto errMsg {cudaGetErrorString(err)};
      spdlog::error("The GPU id {} was unable to be initialized with cuda error \"{}\"; Aborting!", device_id_, errMsg);
      throw std::runtime_error(errMsg);
    }

    cudaDeviceProp props{};
    if(auto err = cudaGetDeviceProperties(&props, device_id_); err != cudaSuccess)
    {
      spdlog::warn("Error getting GPU info for id {}: {}", device_id_, cudaGetErrorString(err)); 
    }
    else
      spdlog::info("Initialized on GPU id {}: {} ({:.1f} MiB)", device_id_, props.name, static_cast<double>(props.totalGlobalMem)/(1UL << 20));
  }
}
