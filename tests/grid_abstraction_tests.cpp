#include "core/grid.h"

int main()
{
  using magatama::core::GridSpec;
  static_assert(GridSpec{}.rank() == 0);
  static_assert(GridSpec{ .grid_dims = { 10, 4, 5 } }.rank() == 3);

  const GridSpec test { .grid_dims = { 10, 0, 5 } };
  if (test.rank() != 1)
    return 1;
  return 0;
}
