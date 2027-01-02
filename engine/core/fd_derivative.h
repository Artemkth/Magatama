#pragma once
#include <concepts>
#include <array>
#include <algorithm>
#include "engine_config.h"

namespace magatama::fd
{
  using magatama::core::def_scalar_type;
  using int_type = int;

  enum class Boundary {
    None,
    Neumann,
    Dirichlet
  };

  struct StencilSpec {
    Boundary boundary = Boundary::None;
    int_type offset = 0;

    constexpr bool operator==(const StencilSpec&) const = default;
  };
  template<int_type N>
    constexpr StencilSpec Offset{Boundary::None, N};
  template<int_type N>
    constexpr StencilSpec Neumann{Boundary::Neumann, N};
  template<int_type N>
    constexpr StencilSpec Dirichlet{Boundary::Dirichlet, N};

  template<std::size_t N, std::floating_point T>
    struct StencilDesc {
      std::array<T, N> coefs;

      T bound_cor{};
      int_type start_offset{};
    };

  consteval bool _valid_offset(std::size_t n_pts, int_type offset)
  {
    if (n_pts == 0)
      return false;

    const auto midpoint = static_cast<int_type>((n_pts - 1)/2);

    return offset >= -midpoint and offset < static_cast<int_type>(n_pts) - midpoint;
  }

  template<
    std::size_t d_ord,
    std::size_t n_pts,
    StencilSpec spec = Offset<0>,
    std::floating_point T = def_scalar_type >
      requires(
          n_pts > 2 and     //at least 2 points
          n_pts < std::numeric_limits<int_type>::max() and 
          d_ord > 0 and     //only for derivatives, trivial otherwise
          d_ord < n_pts and //need enough equations to solve for the derivative
          _valid_offset(n_pts, spec.offset)  //and offset is within the sampling range
        )
    consteval auto stencil() -> StencilDesc<n_pts, T>
    {
      constexpr auto out_len {n_pts + (spec.boundary == Boundary::None? 0:1)};
      const int_type start_offset = static_cast<int_type>((n_pts-1)/2) + spec.offset ;
      StencilDesc<n_pts, T> result{.start_offset = start_offset};

      int_type eq_array[n_pts][n_pts + out_len]{};
      //helper to map target derivative to the last column
      auto map_col = [](std::size_t col) -> std::size_t{
        //trivial if we target the highest available derivative
        if constexpr( d_ord == n_pts - 1)
          return col;

        return col < d_ord ? col : (col == d_ord? n_pts-1 : col -1);
      };
      for(auto pt_id = 0; pt_id < n_pts; pt_id++)
      {
        //set the 0 derivative out of loop for implementation of 0!
        //map_col(0) is redundant here since d_ord > 0, but whatev
        eq_array[pt_id][n_pts - 1] = 1;

        int_type fact {1};
        for( int_type der = 1; der < n_pts; der++ )
        {
          fact *= der;
          eq_array[pt_id][n_pts - 1 - map_col(der)] = der * (start_offset+pt_id) * eq_array[pt_id][n_pts-1-map_col(der-1)];
        }
        eq_array[pt_id][n_pts + pt_id] = fact;
        if constexpr(spec.boundary == Boundary::Dirichlet)
          eq_array[pt_id][n_pts + out_len - 1] = -fact;
        else if constexpr(spec.boundary == Boundary::Neumann)
          eq_array[pt_id][n_pts + out_len - 1] = -fact*(start_offset+pt_id);
      }

      //solve the system, subtracting rows each other to form upper diagonal matrix
      for(int_type pt_id = 1; pt_id < n_pts + out_len; pt_id++)
      {
        const auto mult { eq_array[pt_id-1][pt_id] / eq_array[pt_id][pt_id] };
        for(int_type i = pt_id; i < out_len; i++)
          eq_array[pt_id][i] -= eq_array[pt_id - 1][i] * mult;
      }

      //populate and output the result
      const auto norm_coef { static_cast<T>(1)/eq_array[n_pts-1][n_pts-1] };
      std::transform(eq_array[n_pts-1][n_pts], eq_array[n_pts-1][2*n_pts], result.coefs,
          [norm_coef](const auto val){return norm_coef*val;});
      if constexpr(spec.boundary != Boundary::None)
        result.bound_cor = eq_array[n_pts-1][n_pts+out_len-1] * norm_coef;

      return result;
    }
}
