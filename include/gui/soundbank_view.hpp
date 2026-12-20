#pragma once

class AudioEngine; // Forward declaration

class SoundbankView {
  public:
    void render(AudioEngine& audio_engine, bool* show);
};