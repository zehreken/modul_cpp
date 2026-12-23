#pragma once

class Soundbank; // Forward declaration

class SoundbankView {
  public:
    void render(Soundbank& soundbank, bool* show);
};