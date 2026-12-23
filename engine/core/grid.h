#pragma once

#include "engine_config.h"
#include <array>
#include <algorithm>
#include <ranges>
#include <numeric>
#include <span>

namespace magatama::core
{
  struct GridSpec {
    public:
      using grid_index_type = index_type;

    private:
      //internal storage, first 0 member marks the extent
      //if first member is 0, no grid is set
      std::array<grid_index_type, max_dim> canonical_size{};
      std::array<bool, max_dim> periodic{};
      std::array<grid_index_type, max_dim> index_map {};

      //get the effective dims end iterator
      constexpr auto cend() const
      { return std::ranges::find(canonical_size, 0); }

    public:
      constexpr void clear() noexcept
      { canonical_size.fill(0u); }
      constexpr bool empty() const noexcept
      { return canonical_size[0] == 0; }
      constexpr auto rank() const noexcept -> decltype(max_dim)
      { return cend() - canonical_size.cbegin(); }
      constexpr auto canonicalGridDims() const noexcept
      { return std::span{ canonical_size.data(), rank() }; }

      //c-tor
      template<std::size_t N>
        requires(N > 0 && N <= max_dim) //for when size_t becomes signed :p
        constexpr explicit GridSpec(
            const std::array<grid_index_type, N>& dims, 
            const std::array<bool, N>& per = {} ) //false by default
        {
          std::iota(index_map.begin(), index_map.end(), 0);
          //sort to determine canonical order
          std::ranges::sort(index_map, {},
              [&](auto i) { return std::tuple{dims[i], not periodic[i], i}; });
        }
  };
}
