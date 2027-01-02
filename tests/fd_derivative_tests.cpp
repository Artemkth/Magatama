#include "core/fd_derivative.h"

#include <array>
#include <type_traits>
#include <utility>

namespace
{
  using namespace magatama::fd;

  constexpr bool close(long double a, long double b, long double eps = 1e-11L)
  {
    const auto diff = a - b;
    return diff >= -eps && diff <= eps;
  }

  template<std::size_t N, typename T, typename U>
  constexpr bool same_coefs(const StencilDesc<N, T>& stencil, const std::array<U, N>& expected,
                            long double eps = 1e-11L)
  {
    for (std::size_t i = 0; i < N; ++i)
      if (!close(stencil.coefs[i], expected[i], eps))
        return false;
    return true;
  }

  // Verify exact rational elimination independently, including a zero pivot
  // requiring a row swap. The solution is (1/6, 1/2).
  constexpr std::array<std::array<detail::integer, 3>, 2> pivot_system{{{0, 2, 1}, {3, 1, 1}}};
  constexpr auto pivot_weights = detail::solve(pivot_system);
  static_assert(pivot_weights.denominator != 0);
  static_assert(pivot_weights.numerators[0] * 6 == pivot_weights.denominator);
  static_assert(pivot_weights.numerators[1] * 2 == pivot_weights.denominator);
  static_assert(detail::bareiss_step(3, 5, 2, 3, -3) == -3);
#if defined(__SIZEOF_INT128__) && !defined(_MSC_VER)
  // The numerator products overflow int64, but the divided result is one.
  constexpr detail::integer big = detail::integer{1} << 40;
  static_assert(detail::bareiss_step(big, big, big, big - 1, big) == 1);
#endif

  constexpr auto d1_3 = stencil<1, 3, Offset<0>, double>();
  static_assert(d1_3.start_offset == 1 && d1_3.bound_cor == 0);
  static_assert(d1_3.coefs == std::array{-0.5, 0., 0.5});
  static_assert(stencil<1, 5, Offset<0>, double>().coefs[2] == 0.);
  static_assert(stencil<3, 7, Offset<0>, double>().coefs[3] == 0.);
  constexpr auto d2_3 = stencil<2, 3>();
  static_assert(std::is_same_v<decltype(d2_3.coefs)::value_type, def_scalar_type>);
  static_assert(same_coefs(d2_3, std::array{1., -2., 1.}));
  static_assert(same_coefs(stencil<1, 5, Offset<0>, double>(),
                          std::array{1./12, -2./3, 0., 2./3, -1./12}));
  static_assert(same_coefs(stencil<2, 5, Offset<0>, double>(),
                          std::array{-1./12, 4./3, -2.5, 4./3, -1./12}));

  constexpr auto forward = stencil<1, 3, Offset<-1>, double>();
  constexpr auto backward = stencil<1, 3, Offset<1>, double>();
  static_assert(forward.start_offset == 0 && backward.start_offset == 2);
  static_assert(same_coefs(forward, std::array{-1.5, 2., -0.5}));
  static_assert(same_coefs(backward, std::array{0.5, -2., 1.5}));
  static_assert(same_coefs(stencil<1, 2>(), std::array{-1., 1.}));
  static_assert(same_coefs(stencil<1, 2, Offset<1>>(), std::array{-1., 1.}));

  // Neumann condition at the first sample: f'(0) is independent of f(0).
  constexpr auto nodal_neumann = stencil<2, 5, Neumann<0>, double>();
  static_assert(nodal_neumann.start_offset == 0);
  static_assert(same_coefs(nodal_neumann,
                         std::array{-415./72, 576./72, -216./72, 64./72, -9./72}));
  static_assert(close(nodal_neumann.bound_cor, -25./6));
  constexpr auto two_node = stencil<2, 2, Neumann<0>, double>();
  static_assert(same_coefs(two_node, std::array{-2., 2.}));
  static_assert(close(two_node.bound_cor, -2));
  constexpr auto known_d1 = stencil<1, 3, Neumann<0>, double>();
  static_assert(known_d1.coefs == std::array{0., 0., 0.});
  static_assert(known_d1.bound_cor == 1);

  // Neumann at the face is the usual two-point cell-centred exchange stencil.
  constexpr auto face_neumann = stencil<2, 2, Neumann<0, BoundaryLocation::Face>, double>();
  static_assert(face_neumann.start_offset == 0);
  static_assert(same_coefs(face_neumann, std::array{-1., 1.}));
  static_assert(close(face_neumann.bound_cor, -1));

  // Nodal Dirichlet supplies the boundary value separately from the samples.
  constexpr auto nodal_dirichlet = stencil<1, 2, Dirichlet<0>, double>();
  static_assert(nodal_dirichlet.start_offset == -1);
  static_assert(same_coefs(nodal_dirichlet, std::array{2., -0.5}));
  static_assert(close(nodal_dirichlet.bound_cor, -1.5));
  constexpr auto face_dirichlet = stencil<2, 2, Dirichlet<0, BoundaryLocation::Face>, double>();
  static_assert(same_coefs(face_dirichlet, std::array{-4., 4./3}));
  static_assert(close(face_dirichlet.bound_cor, 8./3));

  // Check reproduction of all polynomial moments independently using monomials
  // in physical grid units (the generator doubles coordinates at faces).
  constexpr long double pow_int(long double x, std::size_t k)
  {
    long double result = 1;
    while (k-- > 0) result *= x;
    return result;
  }

  template<std::size_t D, std::size_t N, StencilSpec Spec>
  consteval bool reproduces_polynomials()
  {
    constexpr auto st = stencil<D, N, Spec, double>();
    constexpr auto degree = N - 1 + (Spec.boundary != Boundary::None);
    for (std::size_t k = 0; k <= degree; ++k)
    {
      long double value = 0;
      for (std::size_t i = 0; i < N; ++i)
        value += st.coefs[i] * pow_int(static_cast<long double>(i) - st.start_offset, k);
      if constexpr (Spec.boundary != Boundary::None)
      {
        constexpr auto b = -static_cast<long double>(Spec.offset)
                         - (Spec.location == BoundaryLocation::Face ? 0.5L : 0.0L);
        if constexpr (Spec.boundary == Boundary::Neumann)
          value += k == 0 ? 0 : st.bound_cor * static_cast<long double>(k) * pow_int(b, k - 1);
        else
          value += st.bound_cor * pow_int(b, k);
      }
      long double expected = 0;
      if (k == D)
      {
        expected = 1;
        for (std::size_t j = 1; j <= D; ++j) expected *= j;
      }
      if (!close(value, expected, 1e-9L)) return false;
    }
    return true;
  }

  template<std::size_t D, std::size_t N, std::size_t... I>
  consteval bool all_offsets(std::index_sequence<I...>)
  {
    return (reproduces_polynomials<D, N, Offset<static_cast<int>(I) - static_cast<int>((N - 1)/2)>>() && ...);
  }

  template<std::size_t D, std::size_t N, BoundaryLocation Loc, std::size_t... I>
  consteval bool all_boundaries(std::index_sequence<I...>)
  {
    return ((reproduces_polynomials<D, N, Neumann<static_cast<int>(I), Loc>>() &&
             reproduces_polynomials<D, N, Dirichlet<static_cast<int>(I), Loc>>()) && ...);
  }

  static_assert(all_offsets<1, 2>(std::make_index_sequence<2>{}));
  static_assert(all_offsets<1, 4>(std::make_index_sequence<4>{}));
  static_assert(all_offsets<2, 5>(std::make_index_sequence<5>{}));
  static_assert(all_offsets<3, 7>(std::make_index_sequence<7>{}));
  static_assert(all_boundaries<1, 3, BoundaryLocation::Node>(std::make_index_sequence<3>{}));
  static_assert(all_boundaries<2, 5, BoundaryLocation::Node>(std::make_index_sequence<5>{}));
  static_assert(all_boundaries<2, 5, BoundaryLocation::Face>(std::make_index_sequence<5>{}));
  static_assert(all_boundaries<3, 4, BoundaryLocation::Face>(std::make_index_sequence<4>{}));
  static_assert(reproduces_polynomials<2, 2, Dirichlet<2>>());

  template<std::size_t D, std::size_t N, StencilSpec Spec = Offset<0>>
  concept ValidStencil = requires { stencil<D, N, Spec>(); };
  static_assert(!ValidStencil<0, 3> && !ValidStencil<1, 0> && !ValidStencil<1, 1>);
  static_assert(!ValidStencil<3, 3> && ValidStencil<3, 3, Neumann<0>>);
  static_assert(!ValidStencil<1, 3, Offset<-2>> && !ValidStencil<1, 3, Offset<2>>);
  static_assert(!ValidStencil<1, 3, Neumann<-1>> && !ValidStencil<1, 3, Neumann<3>>);
  static_assert(!ValidStencil<1, 3, Dirichlet<4>> && !ValidStencil<1, 3, Dirichlet<3, BoundaryLocation::Face>>);
  static_assert(ValidStencil<1, 3, Dirichlet<3>>);
}

int main() {}
