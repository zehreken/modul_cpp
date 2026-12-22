#pragma once

#include <vector>

class Soundbank {
  public:
    Soundbank();

  private:
    std::vector<std::vector<float>> sounds_;
};