#pragma once

class AudioEngine;
class Soundbank;

class SequencerView {
  public:
    void render(AudioEngine& audio_engine, Soundbank& soundbank, bool* show);
};