#pragma once

#include <string>
#include <unordered_map>
#include <vector>

class Soundbank {
  public:
    Soundbank();
    const std::unordered_map<std::string, std::vector<float>>& get() const {
        return name_to_sound_;
    };

  private:
    std::unordered_map<std::string, std::vector<float>> name_to_sound_;
};