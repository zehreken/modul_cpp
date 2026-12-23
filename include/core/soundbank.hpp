#pragma once

#include <map>
#include <string>
#include <vector>

class Soundbank {
  public:
    Soundbank();
    const std::map<std::string, std::vector<float>>& get() const {
        return name_to_sound_;
    };

  private:
    std::map<std::string, std::vector<float>> name_to_sound_;
};