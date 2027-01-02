#pragma once
#include <concepts>
#include <array>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>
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

  enum class BoundaryLocation {
    Node, // boundary at a grid node
    Face  // boundary half a cell before the first sample
  };

  struct StencilSpec {
    Boundary boundary = Boundary::None;
    int_type offset = 0;
    BoundaryLocation location = BoundaryLocation::Node;

    constexpr bool operator==(const StencilSpec&) const = default;
  };
  template<int_type N>
    inline constexpr StencilSpec Offset{Boundary::None, N};
  template<int_type N, BoundaryLocation Location = BoundaryLocation::Node>
    inline constexpr StencilSpec Neumann{Boundary::Neumann, N, Location};
  template<int_type N, BoundaryLocation Location = BoundaryLocation::Node>
    inline constexpr StencilSpec Dirichlet{Boundary::Dirichlet, N, Location};

  template<std::size_t N, std::floating_point T>
    struct StencilDesc {
      std::array<T, N> coefs{};

      T bound_cor{};
      // Sample i is at (i - start_offset) * h relative to the evaluation point.
      int_type start_offset{};
    };

  namespace detail
  {
    // Offset<N> shifts the evaluation index from the midpoint of the samples.
    // Boundary offsets instead count grid spacings inwards from the leftmost
    // grid node. For a face boundary, offset 0 is the first cell centre.
    // A nodal Dirichlet boundary supplies the value at node 0, so its independent
    // samples begin at node 1 (and the evaluation point may be node 0).
    consteval bool valid_spec(std::size_t n_pts, StencilSpec spec)
    {
      if (spec.boundary == Boundary::None)
      {
        const auto midpoint = static_cast<int_type>((n_pts - 1)/2);
        return spec.location == BoundaryLocation::Node
            && spec.offset >= -midpoint && spec.offset < static_cast<int_type>(n_pts) - midpoint;
      }
      if (spec.boundary != Boundary::Neumann && spec.boundary != Boundary::Dirichlet)
        return false;
      if (spec.location != BoundaryLocation::Node && spec.location != BoundaryLocation::Face)
        return false;
      const bool skip_boundary_node = spec.boundary == Boundary::Dirichlet
                                    && spec.location == BoundaryLocation::Node;
      return spec.offset >= 0 && static_cast<std::size_t>(spec.offset) < n_pts + skip_boundary_node;
    }

    using integer = std::int64_t;

    consteval integer checked_mul(integer a, integer b)
    {
      constexpr auto lo = std::numeric_limits<integer>::min();
      constexpr auto hi = std::numeric_limits<integer>::max();
      if (a == 0 || b == 0)
        return 0;
      if (a > 0 ? (b > 0 ? a > hi/b : b < lo/a)
                : (b > 0 ? a < lo/b : a < hi/b))
        throw "Finite-difference integer overflow";
      return a*b;
    }

    // Compute the Bareiss update (a*b - c*d)/previous exactly. Use a wider
    // intermediate where available: the numerator can overflow int64 even
    // when the divided result fits. Other compilers get checked int64 math.
    consteval integer bareiss_step(integer a, integer b, integer c, integer d, integer previous)
    {
      if (previous == 0)
        throw "Zero previous Bareiss pivot";
      constexpr auto lo = std::numeric_limits<integer>::min();
      constexpr auto hi = std::numeric_limits<integer>::max();
#if defined(__SIZEOF_INT128__) && !defined(_MSC_VER)
      __extension__ using wide_integer = __int128;
      const auto numerator = static_cast<wide_integer>(a)*b - static_cast<wide_integer>(c)*d;
#else
      const auto lhs = checked_mul(a, b);
      const auto rhs = checked_mul(c, d);
      if ((rhs > 0 && lhs < lo + rhs) || (rhs < 0 && lhs > hi + rhs))
        throw "Finite-difference integer overflow in Bareiss subtraction";
      const auto numerator = lhs - rhs;
      if (numerator == lo && previous == -1)
        throw "Finite-difference integer overflow in Bareiss division";
#endif
      if (numerator % previous != 0)
        throw "Non-exact Bareiss division";
      const auto result = numerator / previous;
      if (result < lo || result > hi)
        throw "Finite-difference integer overflow in Bareiss result";
      return static_cast<integer>(result);
    }

    template<std::size_t N>
    struct RationalWeights {
      std::array<integer, N> numerators{};
      integer denominator{};
    };

    template<std::size_t N>
      consteval auto solve(std::array<std::array<integer, N + 1>, N> a) -> RationalWeights<N>
      {
        // Fraction-free Gauss-Jordan (Bareiss/Montante). Unlike forward-only
        // elimination, this eliminates above and below each pivot, yielding
        // a diagonal matrix with one common denominator, and no back solve.
        integer previous = 1;
        for (std::size_t k = 0; k < N; ++k)
        {
          auto pivot_row = k;
          while (pivot_row < N && a[pivot_row][k] == 0)
            ++pivot_row;
          if (pivot_row == N)
            throw "Singular finite-difference moment system";
          if (pivot_row != k)
            std::swap(a[pivot_row], a[k]);
          const auto pivot = a[k][k];

          for (std::size_t i = 0; i < N; ++i)
          {
            if (i == k) continue;
            const auto entry = a[i][k];
            // Even if entry == 0, the other elements need rescaling.
            for (std::size_t j = 0; j <= N; ++j)
              if (j != k)
                a[i][j] = bareiss_step(pivot, a[i][j], entry, a[k][j], previous);
            a[i][k] = 0;
          }
          previous = pivot;
        }

        RationalWeights<N> result{.denominator = previous};
        for (std::size_t i = 0; i < N; ++i)
          result.numerators[i] = a[i][N];
        return result;
      }

  }

  template<
    std::size_t d_ord,
    std::size_t n_pts,
    StencilSpec spec = Offset<0>,
    std::floating_point T = def_scalar_type >
      requires(
          n_pts >= 2 and
          n_pts < static_cast<std::size_t>(std::numeric_limits<int_type>::max()) and
          d_ord > 0 and
          d_ord < n_pts + (spec.boundary != Boundary::None) and
          detail::valid_spec(n_pts, spec)
        )
    consteval auto stencil() -> StencilDesc<n_pts, T>
    {
      constexpr bool has_boundary = spec.boundary != Boundary::None;
      constexpr auto n_eq = n_pts + has_boundary;
      constexpr bool skip_boundary_node = spec.boundary == Boundary::Dirichlet
                                        && spec.location == BoundaryLocation::Node;
      constexpr int_type start_offset = has_boundary
        ? spec.offset - static_cast<int_type>(skip_boundary_node)
        : static_cast<int_type>((n_pts - 1)/2) + spec.offset;
      StencilDesc<n_pts, T> result{.start_offset = start_offset};

      // Use the unnormalized monomial basis u^k instead of x^k/k!, where
      // u = scale*x and x is the dimensionless grid coordinate. Doubling
      // the coordinate for face conditions makes every datum integral.
      // The unit RHS selects the monomial coefficient of degree d_ord.
      // After solving, recover the derivative with the factor d_ord!*scale^d_ord.
      constexpr detail::integer scale = spec.location == BoundaryLocation::Face ? 2 : 1;
      std::array<std::array<detail::integer, n_eq + 1>, n_eq> eq_array{};
      for (std::size_t j = 0; j < n_pts; ++j)
      {
        const auto u = scale * (static_cast<detail::integer>(j) - start_offset);
        eq_array[0][j] = 1;
        for (std::size_t k = 1; k < n_eq; ++k)
          eq_array[k][j] = detail::checked_mul(eq_array[k - 1][j], u);
      }

      if constexpr (has_boundary)
      {
        constexpr auto u = -scale * static_cast<detail::integer>(spec.offset)
          - (spec.location == BoundaryLocation::Face ? 1 : 0);
        // Dirichlet evaluates u^k; Neumann evaluates d(u^k)/dx.
        // Including scale here keeps the boundary datum in the same units
        // as a nodal Neumann condition, without scaling it again at output.
        if constexpr (spec.boundary == Boundary::Neumann)
        {
          detail::integer power = 1;
          for (std::size_t k = 1; k < n_eq; ++k)
          {
            eq_array[k][n_pts] = detail::checked_mul(detail::checked_mul(scale, static_cast<detail::integer>(k)), power);
            if (k + 1 < n_eq)
              power = detail::checked_mul(power, u);
          }
        }
        else
        {
          eq_array[0][n_pts] = 1;
          for (std::size_t k = 1; k < n_eq; ++k)
            eq_array[k][n_pts] = detail::checked_mul(eq_array[k - 1][n_pts], u);
        }
      }
      eq_array[d_ord][n_eq] = 1;

      const auto weights = detail::solve(eq_array);
      detail::integer factor = 1;
      for (std::size_t k = 1; k <= d_ord; ++k)
        factor = detail::checked_mul(detail::checked_mul(factor, static_cast<detail::integer>(k)), scale);

      // One final conversion from an exact rational; zero numerators stay zero.
      const auto convert = [factor, denominator = weights.denominator](auto numerator) {
        return static_cast<T>(static_cast<long double>(numerator) * factor / denominator);
      };
      std::transform(weights.numerators.begin(), weights.numerators.begin() + n_pts,
                     result.coefs.begin(), convert);
      if constexpr (has_boundary)
        result.bound_cor = convert(weights.numerators[n_pts]);

      // For spacing h, divide the weighted sum by h^d_ord. Before division,
      // add bound_cor * f_boundary for Dirichlet or bound_cor * h * (df/dx)
      // at the boundary for Neumann (not the outward normal derivative).
      return result;
    }
}

