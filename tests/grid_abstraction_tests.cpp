#include "core/grid.h"

#include <algorithm>
#include <array>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace
{
  using namespace magatama::core;

  static_assert(GridSpec{}.empty() && GridSpec{}.rank() == 0);
  static_assert(GridSpec{}.nodesCount() == 0);
  constexpr GridSpec terminated { .grid_dims = { 10, 0, 5 } };
  static_assert(terminated.rank() == 1 && terminated.nodesCount() == 10);
  constexpr GridSpec full { .grid_dims = { 10, 4, 5 } };
  static_assert(full.rank() == 3 && full.nodesCount() == 200);

  constexpr SmartGridSpec line({256, 1});
  static_assert(std::ranges::equal(line.canonicalGridSize(), std::array{256}));
  static_assert(line.rank() == 1 && line.canonicalSpec().rank() == 1);
  static_assert(line.canonicalSpec().nodesCount() == 256);
  static_assert(line.canonicalSpec().grid_periodic == std::array{false, false, false});

  // Keep the periodic singleton and drop the other one.
  constexpr SmartGridSpec plane({1, 1, 8}, std::array{false, true, false});
  static_assert(std::ranges::equal(plane.canonicalGridSize(), std::array{8, 1}));
  static_assert(plane.rank() == 2);
  static_assert(plane.axesMap() == std::array{2u, 1u, 0u});
  static_assert(plane.canonicalSpec().grid_dims == std::array<index_type, 3>{8, 1, 0});
  static_assert(plane.canonicalSpec().grid_periodic == std::array{false, true, false});

  // Equal extents retain their original order, including their boundary flags.
  constexpr SmartGridSpec volume({8, 16, 8}, {true, false, false});
  static_assert(std::ranges::equal(volume.canonicalGridSize(), std::array{16, 8, 8}));
  static_assert(volume.rank() == 3);
  static_assert(volume.axesMap() == std::array{1u, 0u, 2u});
  static_assert(volume.canonicalSpec().grid_dims == std::array<index_type, 3>{16, 8, 8});
  static_assert(volume.canonicalSpec().grid_periodic == std::array{false, true, false});
  static_assert(volume.canonicalSpec().nodesCount() == 1024);

  template<class Exception, std::size_t N>
  bool rejects(const index_type (&dims)[N], const char* description)
  {
    try {
      (void)SmartGridSpec(dims);
    } catch (const Exception&) {
      return true;
    }
    std::cerr << "Unexpectedly accepted " << description << '\n';
    return false;
  }
}

int main()
{
  constexpr auto limit = std::numeric_limits<index_type>::max();
  return rejects<std::invalid_argument>({0}, "zero extent")
      && rejects<std::invalid_argument>({8, -1}, "negative extent")
      && rejects<std::invalid_argument>({1, 1, 1}, "effective rank zero")
      //TODO: implement check that index_type is not some small type which can actually fit after being cubed lol
      && rejects<std::overflow_error>({limit, limit, limit}, "node count overflow")
      ? 0 : 1;
}
