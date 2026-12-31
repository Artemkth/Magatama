#pragma once

#include "engine_config.h"
#include "magatama_export.h"
#include <array>
#include <algorithm>
#include <numeric>
#include <functional>
#include <limits>
#include <stdexcept>
#include <tuple>
#include <span>

namespace magatama::core
{
  //internal raw type to template off of
  struct MAGATAMA_EXPORT GridSpec {
    using grid_index_type = index_type;

    //storing grid dimensions in a 0 terminated array
    std::array<grid_index_type, max_dim> grid_dims {};
    std::array<bool, max_dim> grid_periodic {};

    [[nodiscard]] constexpr bool empty() const noexcept
    { return grid_dims[0] == 0; }

    constexpr auto rank() const noexcept
    {
      const auto zero_el_it { std::ranges::find(grid_dims, 0) };
      return static_cast<rank_type>(zero_el_it - grid_dims.cbegin());
    }

    constexpr void clear()
    { *this = {}; }

    constexpr std::size_t nodesCount() const noexcept
    {
      if(empty())
        return 0;

      return std::accumulate(
          grid_dims.cbegin(),
          std::ranges::next(grid_dims.cbegin(), rank()),
          std::size_t{1}, std::multiplies<>{} );
    }
  };

  class MAGATAMA_EXPORT SmartGridSpec {
    private:
      //storage for canonized grid specification
      GridSpec spec;
      std::array<rank_type, max_dim> axes_map {};
      rank_type effective_rank {};

    public:
      using grid_index_type = index_type;

      constexpr const GridSpec& canonicalSpec() const noexcept { return spec; }
      constexpr const auto& axesMap() const noexcept { return axes_map; }
      constexpr rank_type rank() const noexcept { return effective_rank; }

      //smart canonizing c-tor
      template<std::size_t N>
        requires( N > 0 && N <= max_dim )
        constexpr explicit SmartGridSpec( const index_type (&grid_size)[N], std::array<bool, N> periodic = {} )
        {
          //first check the grid_size dimensions
          std::accumulate(
              grid_size, grid_size+N, std::size_t{1},
              [](std::size_t acc, index_type dim)
              {
                if (dim <= 0)
                  throw std::invalid_argument("Grid dimensions must all be positive!");

                if (acc > std::numeric_limits<std::size_t>::max() / dim)
                  throw std::overflow_error("Grid node count exceeds size_t");

                return acc*dim;
              });

          //next sort out the canonical mapping
          std::iota(axes_map.begin(), axes_map.end(), 0);
          static_assert(max_dim <= std::numeric_limits<int>::max());
          std::ranges::sort(
              axes_map.begin(), axes_map.begin() + N, std::ranges::greater{},
              [&](const rank_type axis_id)
              {
                return std::make_tuple(
                      grid_size[axis_id] != 1 || periodic[axis_id], //classify the non-periodic 1-thick dimensions out
                      grid_size[axis_id],                                 //and then sort descending order by the dimension size
                      -static_cast<int>(axis_id));
              });
          //expected end result: sorted so that real dimensions are at a front in descending order
          //dimensions with same size are kept in original order (stable sort not yet constexpr in c++20)
          effective_rank = std::ranges::count_if(
              axes_map.cbegin(), axes_map.cbegin()+N,
              [&](const auto axis_id){ return grid_size[axis_id] != 1 || periodic[axis_id]; });
          if (effective_rank == 0)
            throw std::invalid_argument("The grid sizes provided have effective rank 0, unsupported!");

          //set the grid
          for(rank_type i = 0; i < effective_rank; i++)
          {
            const auto axis { axes_map[i] };

            //spec is already clear because this is c-tor
            spec.grid_dims[i] = grid_size[axis];
            spec.grid_periodic[i] = periodic[axis];
          }
        }

      constexpr auto canonicalGridSize() const noexcept
      { return std::span{spec.grid_dims.data(), effective_rank}; }
  };
}

