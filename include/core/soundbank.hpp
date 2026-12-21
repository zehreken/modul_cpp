#pragma once

#include <vector>

class Soundbank {
  public:
    void init();

  private:
    std::vector<std::vector<float>> sounds_;
};