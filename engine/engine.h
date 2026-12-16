#pragma once
#include "magatama_export.h"

namespace magatama
{
  class MAGATAMA_EXPORT MagEngine {
    private:
      const int device_id_;

    public:
      MagEngine(int device_id = 0);

      //should also delete the copy constructors automatically
      MagEngine(MagEngine&&) = default;
      MagEngine& operator=(MagEngine&&) = delete;
  };
}
