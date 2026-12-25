#pragma once

class AudioEngine; // Forward declaration
class Soundbank;   // Forward declaration

class SoundbankView {
  public:
    void render(AudioEngine& audio_engine, Soundbank& soundbank, bool* show);
};