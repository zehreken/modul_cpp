#pragma once

#include "core/soundbank.hpp"
#include "gui/controls_view.hpp"
#include "gui/metronome_view.hpp"
#include "gui/mixer_view.hpp"
#include "gui/render_view.hpp"
#include "gui/scope_view.hpp"
#include "gui/sequencer_view.hpp"
#include "gui/soundbank_view.hpp"
#include "gui/stats_view.hpp"
#include "gui/tape_view.hpp"

class AudioEngine;  // Forward declaration
class Scene;        // Forward declaration
class AudioDevices; // Forward declaration

class MainView {
  public:
    MainView(AudioEngine& audio_engine);
    void render_project_popup(AudioEngine& audio_engine);
    void render(AudioEngine& audio_engine, Scene& scene, Soundbank& soundbank);

  private:
    StatsView stats_view_;
    ScopeView scope_view_;
    MixerView mixer_view_;
    MetronomeView metronome_view_;
    RenderView render_view_;
    TapeView tape_view_;
    ControlsView controls_view_;
    SoundbankView soundbank_view_;
    SequencerView sequencer_view_;

    bool show_devices_view_{true};
    bool show_scope_view_{false};
    bool show_mixer_view_{true};
    bool show_metronome_view_{true};
    bool show_render_view_{false};
    bool show_tape_view_{true};
    bool show_controls_view_{true};
    bool show_soundbank_view_{true};
    bool show_sequencer_view_{true};

    ProjectConfig project_config_;
    AudioDevices audio_devices_;
};