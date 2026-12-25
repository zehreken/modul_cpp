#pragma once

#include <atomic>
#include <memory>
#include <string>
#include <vector>

#include "constants.hpp"
#include "core/metronome.hpp"
#include "core/tape.hpp"

struct ProjectConfig {
    int bpm_{120};
    int bar_count_{4};
    int playback_device_id_{0};
    int capture_device_id_{0};
};

struct AudioDeviceInfo {
    std::string name_;
    int channels_;
    int format_;
    int sample_rate_;
    int id_index_;
    bool is_default_;
};

struct AudioDevices {
    std::vector<AudioDeviceInfo> playback_devices_;
    std::vector<AudioDeviceInfo> capture_devices_;
};

struct Voice {
    const std::vector<float>* frames_;
    uint32_t index_;
};

class AudioEngine {
  public:
    explicit AudioEngine();
    ~AudioEngine();

    AudioEngine(const AudioEngine&) = delete;
    AudioEngine& operator=(const AudioEngine&) = delete;

    bool init(ProjectConfig project_config);
    void update();
    void shutdown();

    AudioDevices get_audio_devices();

    void set_frequency(float freq) {
        frequency_.store(freq, std::memory_order_relaxed);
    };
    float get_frequency() const {
        return frequency_.load(std::memory_order_relaxed);
    };

    void set_volume(float volume) {
        master_volume_.store(volume, std::memory_order_relaxed);
    };
    float get_volume() const {
        return master_volume_.load(std::memory_order_relaxed);
    };

    void toggle_write_disk();
    bool can_write_disk() const {
        return can_write_disk_.load(std::memory_order_relaxed);
    }

    void toggle_play_through();
    bool can_play_through() const;

    void toggle_record();
    bool can_record() const;

    void toggle_metronome();
    bool can_metronome_beep() const { return metronome_->can_beep(); }
    int get_beat_count() const { return metronome_->get_beat_count(); }
    float get_metronome_volume() const {
        return metronome_volume_.load(std::memory_order_relaxed);
    }
    void set_metronome_volume(float volume) {
        metronome_volume_.store(volume, std::memory_order_relaxed);
    }

    bool is_master_mute() const;
    void toggle_master_mute();
    void toggle_mute_tape(size_t id);
    bool is_tape_mute(size_t id) const;
    void toggle_solo_tape(size_t id);
    bool is_tape_solo(size_t id) const;
    float get_tape_pan(size_t id) const;
    void set_tape_pan(size_t id, float pan);
    float get_tape_volume(size_t id) const;
    void set_tape_volume(size_t id, float volume);
    void clear_tape(size_t id);
    std::vector<float>& get_view_tape(size_t id);

    void set_selected_tape(size_t id);
    size_t get_selected_tape() const;

    float* get_scope_buffer();

    static constexpr size_t PERIOD_SIZE = 16;   // In frames
    static constexpr size_t BUFFER_SIZE = 4096; // In frames

    int get_bpm() const { return bpm_; }
    int get_bar_count() const { return bar_count_; }
    int get_playback_device_id() const { return playback_device_id_; }
    int get_capture_device_id() const { return capture_device_id_; }
    int get_tape_length() const { return tape_length_; }
    int get_frame_index() const {
        return published_frame_index_.load(std::memory_order_relaxed);
    }

    // Plays from Soundback view
    Voice sample_voice_;

  private:
    static void c_audio_callback(
        struct ma_device* device,
        void* output,
        const void* input,
        unsigned int frame_count
    );
    void write_task();
    void process_audio(
        ma_device* device,
        float* output,
        const float* input,
        unsigned int frame_count
    );

    bool
    select_devices(size_t playback_device_index, size_t capture_device_index);

    struct Impl;
    Impl* impl_;

    int bpm_{120};
    int bar_count_{4};
    size_t playback_device_id_{0};
    size_t capture_device_id_{0};

    std::unique_ptr<Metronome> metronome_;
    std::atomic<float> metronome_volume_{0.5f};

    std::atomic<float> frequency_{440.0f};
    std::atomic<bool> master_mute_{false};
    std::atomic<float> master_volume_{0.5f};
    float phase_{0.0};

    size_t frame_index_{0};
    size_t tape_length_{0};
    std::atomic<int> published_frame_index_{0}; // For UI

    float scope_buffer_[BUFFER_SIZE * 2]{0.0f}; // Channel count(2) hard coded
    size_t scope_write_index_{0};

    Tape tapes_[constants::TAPE_COUNT];
    std::vector<float> view_tapes_[constants::TAPE_COUNT];

    std::atomic<bool> can_write_disk_{false};
    std::atomic<bool> can_play_through_{false};
    std::atomic<bool> can_record_{false};
    std::atomic<bool> can_metronome_run_{false};
    std::atomic<size_t> selected_tape_{0};
    std::atomic<float> tape_volumes_[constants::TAPE_COUNT]{
        1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f
    };
    std::atomic<float> tape_pans_[constants::TAPE_COUNT];
    std::atomic<std::uint8_t> mute_flags_{0};
    std::atomic<std::uint8_t> solo_flags_{0};
};