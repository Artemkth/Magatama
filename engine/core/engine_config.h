#pragma once
#include <cuda/std/cstdint>
#include <cuda/std/type_traits>
#include <cuda/std/limits>

namespace magatama::core
{
  //index type for internal arrays, 32bit for now
  //std::numeric_limits<int32_t>::max() ==  2**31 - 1 == 2147483647
  //with 3 floats able to address 
  // 1D: 12 byte x max = 24 GiB
  //rest even more ridiculously oversized
  using index_type = cuda::std::int32_t;

  using def_scalar_type = float;
  static_assert(sizeof(float) == 4);

  constexpr auto max_dim { 3u };
}
