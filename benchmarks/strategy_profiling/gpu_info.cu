#include <cuda_runtime.h>
#include <CLI/CLI.hpp>
#include <nlohmann/json.hpp>
#include <fstream>
#include <stdexcept>
#include <string>

using nlohmann::json;

int main(int argc, char** argv)
{
  CLI::App app{"GPU metainfo getter"};
  int device = 0;
  std::string outJSON { "results.json" };

  app.add_option("--devices", device, "CUDA device ID")
    ->check(CLI::NonNegativeNumber)
    ->capture_default_str();
  app.add_option("--json", outJSON, "Output JSON path")
    ->capture_default_str();
  CLI11_PARSE(app, argc, argv);

  if(auto err = cudaSetDevice(device); err != cudaSuccess)
    throw std::runtime_error(cudaGetErrorString(err));

  cudaDeviceProp props{};
  if(auto err = cudaGetDeviceProperties(&props, device); err != cudaSuccess)
    throw std::runtime_error(cudaGetErrorString(err));

  int memoryClock{};
  if( auto err = cudaDeviceGetAttribute(&memoryClock, cudaDevAttrMemoryClockRate, device); err != cudaSuccess)
    throw std::runtime_error(cudaGetErrorString(err));

  const int warpsPerSM = props.maxThreadsPerMultiProcessor / props.warpSize;

  json report = {
    {"gpu", {
      {"name", props.name},
      {"compute_capability", {props.major, props.minor}},
      {"cudart_version", CUDART_VERSION}
    }},
    {"execution_resources", {
      {"multiprocessors", props.multiProcessorCount},
      {"warp_size", props.warpSize},
      {"max_grid_dim", props.maxGridSize},
      {"max_block_dim", props.maxThreadsDim},
      {"max_threads_per_block", props.maxThreadsPerBlock},
      {"max_threads_per_sm", props.maxThreadsPerMultiProcessor},
      {"max_warps_per_sm", warpsPerSM},
      {"max_blocks_per_sm", props.maxBlocksPerMultiProcessor},
      {"max_resident_gpu_threads", props.multiProcessorCount * props.maxThreadsPerMultiProcessor},
      {"max_resident_gpu_warps", props.multiProcessorCount * warpsPerSM}
    }},
    {"register_resources", {
      {"registers_per_block", props.regsPerBlock},
      {"registers_per_sm", props.regsPerMultiprocessor}
    }},
    {"memory_resources", {
      {"global_memory", props.totalGlobalMem},
      {"constant_memory", props.totalConstMem},
      {"l2_cache", props.l2CacheSize},
      {"shared_memory_per_sm", props.sharedMemPerMultiprocessor},
      {"shared_memory_per_block", props.sharedMemPerBlock},
      {"shared_memory_per_block_optin", props.sharedMemPerBlockOptin},
      {"memory_bus_width_bits", props.memoryBusWidth}
    }},
    {"alignment_requirements", {
      {"texture_alignment_bytes", props.textureAlignment},
      {"texture_pitch_alignment_bytes", props.texturePitchAlignment},
      {"max_memory_pitch_bytes", props.memPitch}
    }},
    {"execution_capabilities", {
      {"concurrent_kernels", static_cast<bool>(props.concurrentKernels)},
      {"cooperative_launch", static_cast<bool>(props.cooperativeLaunch)},
      {"async_copy_engines", props.asyncEngineCount}
    }},
    {"memory_capabilities", {
      {"unified_addressing", static_cast<bool>(props.unifiedAddressing)},
      {"managed_memory", static_cast<bool>(props.managedMemory)},
      {"concurrent_managed_access", static_cast<bool>(props.concurrentManagedAccess)},
      {"mapped_host_memory", static_cast<bool>(props.canMapHostMemory)},
      {"native_host_atomics", static_cast<bool>(props.hostNativeAtomicSupported)},
      {"pageable_memory_access", static_cast<bool>(props.pageableMemoryAccess)},
      {"peak_memory_clock_mhz", memoryClock / 1000.0},
      {"peak_memory_bandwidth", 2.0 * memoryClock * 1000.0 * props.memoryBusWidth / 8.0}
    }}
  };
#ifdef __NVCC__
  report["nvcc"] = {
    __CUDACC_VER_MAJOR__,
    __CUDACC_VER_MINOR__,
    __CUDACC_VER_BUILD__
  };
#endif
  std::ofstream output(outJSON);
  output << report.dump(2) << '\n';
  output.close();
  if (!output)
    throw std::runtime_error("Could not write GPU report to " + outJSON);
}
