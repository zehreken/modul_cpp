#include "core/audio_engine.hpp"
#include "constants.hpp"
#include "miniaudio.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>
#include <thread>

struct AudioEngine::Impl {
    ma_context context_;
    ma_device device_;
    bool is_device_initialized_{false};
    bool is_context_initialized_{false};
    ma_pcm_rb rb_;
    ma_pcm_rb disk_rb_;
    ma_encoder encoder_;
    std::thread write_task_;
};

void AudioEngine::write_task() {
    while (can_write_disk_.load(std::memory_order_relaxed)) {
        void* read_buffer = nullptr;
        ma_result result;
        ma_uint32 frame_count = static_cast<ma_uint32>(BUFFER_SIZE);
        result = ma_pcm_rb_acquire_read(
            &impl_->disk_rb_, &frame_count, &read_buffer
        );
        if (result != MA_SUCCESS) {
            std::cerr << "Couldn't acquire disk_rb_ read" << '\n';
            continue;
        }
        ma_encoder_write_pcm_frames(
            &impl_->encoder_, read_buffer, frame_count, nullptr
        );
        result = ma_pcm_rb_commit_read(&impl_->disk_rb_, frame_count);
        if (result != MA_SUCCESS) {
            std::cerr << "Couldn't commit disk_rb_ read" << '\n';
            continue;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }

    ma_encoder_uninit(&impl_->encoder_);

    std::cout << "Write thread finished" << '\n';
}

AudioEngine::AudioEngine() : impl_(new Impl()) {
    ma_result result = ma_pcm_rb_init(
        ma_format_f32,
        2,
        AudioEngine::BUFFER_SIZE,
        nullptr,
        nullptr,
        &impl_->rb_
    );
    result = ma_pcm_rb_init(
        ma_format_f32,
        2,
        AudioEngine::BUFFER_SIZE,
        nullptr,
        nullptr,
        &impl_->disk_rb_
    );
    if (result == MA_SUCCESS) {
        std::cout << "Successfully created ring buffers\n";
    } else {
        std::cout << "Failed to create ring buffers\n";
    }
    if (ma_context_init(nullptr, 0, nullptr, &impl_->context_) == MA_SUCCESS) {
        impl_->is_context_initialized_ = true;
        if (select_devices(-1, -1)) // init with default devices
        {
            metronome_ =
                std::make_unique<Metronome>(120, constants::SAMPLE_RATE);
        } else {
            std::cout << "Failed to initialize devices\n";
        }
    }
}

AudioEngine::~AudioEngine() {
    shutdown();
    delete impl_;
};

bool AudioEngine::init(ProjectConfig project_config) {
    if (impl_->is_device_initialized_) {
        ma_device_uninit(&impl_->device_);
        impl_->is_device_initialized_ = false;
        // FIXME: This logs even at the beginning, something is not right
        std::cout << "Uninitialized device.\n";
    }

    std::cout << "BPM: " << project_config.bpm_
              << " Bar count: " << project_config.bar_count_
              << " Capture device: " << project_config.capture_device_id_
              << " Playback device: " << project_config.playback_device_id_
              << std::endl;
    metronome_ = std::make_unique<Metronome>(
        project_config.bpm_, constants::SAMPLE_RATE
    );

    // Currently music time is 4/4, based on this bar length is 4 / (BPM /
    // 60)
    tape_length_ = project_config.bar_count_ * 4 * 60 * constants::SAMPLE_RATE /
                   project_config.bpm_;

    for (auto& tape : tapes_) {
        tape = Tape(tape_length_);
    }

    for (auto& view_tape : view_tapes_) {
        view_tape = std::vector<float>(constants::TAPE_VIEW_SIZE, 0.0f);
    }
    // tape length = bar_count * sample_rate, tapes are mono
    bpm_ = project_config.bpm_;
    bar_count_ = project_config.bar_count_;
    return select_devices(
        project_config.playback_device_id_, project_config.capture_device_id_
    );
}

void AudioEngine::update() {
    void* read_buffer = nullptr;
    ma_result result;
    ma_uint32 frame_count = static_cast<ma_uint32>(BUFFER_SIZE);
    result = ma_pcm_rb_acquire_read(&impl_->rb_, &frame_count, &read_buffer);
    if (result != MA_SUCCESS) {
        return;
    }
    // std::cout << frame_count << " " << BUFFER_SIZE << '\n';
    // memcpy copies in bytes, a frame is 4 bytes * 2(channel) FIXME:
    // hardcoded

    // scope_buffer_[scope_write_index_] = out_left;
    // scope_write_index_ = (scope_write_index_ + 1) % BUFFER_SIZE;
    std::memcpy(scope_buffer_, read_buffer, frame_count * 2 * sizeof(float));
    result = ma_pcm_rb_commit_read(&impl_->rb_, frame_count);
    if (result != MA_SUCCESS) {
        return;
    }
}

void AudioEngine::shutdown() {
    // seq_cst
    can_write_disk_ = false;
    if (impl_->write_task_.joinable())
        impl_->write_task_.join();
    ma_pcm_rb_uninit(&impl_->rb_);
    ma_pcm_rb_uninit(&impl_->disk_rb_);
    if (impl_->is_device_initialized_) {
        ma_device_uninit(&impl_->device_);
        impl_->is_device_initialized_ = false;
    }
    if (impl_->is_context_initialized_) {
        ma_context_uninit(&impl_->context_);
        impl_->is_context_initialized_ = false;
    }
}

AudioDevices AudioEngine::get_audio_devices() {
    std::vector<AudioDeviceInfo> playback_devices;
    ma_device_info* playback_infos = nullptr;
    ma_uint32 playback_count;

    std::vector<AudioDeviceInfo> capture_devices;
    ma_device_info* capture_infos = nullptr;
    ma_uint32 capture_count;

    if (ma_context_get_devices(
            &impl_->context_,
            &playback_infos,
            &playback_count,
            &capture_infos,
            &capture_count
        ) == MA_SUCCESS) {
        for (ma_uint32 i = 0; i < playback_count; ++i) {
            auto info = playback_infos[i];

            AudioDeviceInfo device_info;
            device_info.name_ = info.name;
            device_info.id_index_ = static_cast<int>(i);
            device_info.is_default_ = info.isDefault != 0;
            if (ma_context_get_device_info(
                    &impl_->context_, ma_device_type_playback, &info.id, &info
                ) == MA_SUCCESS) {
                device_info.channels_ =
                    static_cast<int>(info.nativeDataFormats->channels);
                device_info.format_ =
                    static_cast<int>(info.nativeDataFormats->format);
                device_info.sample_rate_ =
                    static_cast<int>(info.nativeDataFormats->sampleRate);
            }
            playback_devices.push_back(device_info);
        }
        for (ma_uint32 i = 0; i < capture_count; ++i) {
            auto info = capture_infos[i];

            AudioDeviceInfo device_info;
            device_info.name_ = info.name;
            device_info.id_index_ = static_cast<int>(i);
            device_info.is_default_ = info.isDefault != 0;
            if (ma_context_get_device_info(
                    &impl_->context_, ma_device_type_capture, &info.id, &info
                ) == MA_SUCCESS) {
                device_info.channels_ =
                    static_cast<int>(info.nativeDataFormats->channels);
                device_info.format_ =
                    static_cast<int>(info.nativeDataFormats->format);
                device_info.sample_rate_ =
                    static_cast<int>(info.nativeDataFormats->sampleRate);
            }
            capture_devices.push_back(device_info);
        }
    }

    AudioDevices devices{playback_devices, capture_devices};
    return devices;
}

bool AudioEngine::select_devices(
    size_t playback_device_index, size_t capture_device_index
) {
    ma_device_config config = ma_device_config_init(ma_device_type_duplex);
    config.playback.format = ma_format_f32;
    config.playback.channels = 2;
    config.capture.format = ma_format_f32;
    config.capture.channels = 2;
    config.sampleRate = static_cast<ma_uint32>(constants::SAMPLE_RATE);
    config.periodSizeInFrames =
        AudioEngine::PERIOD_SIZE; // periodSizeInFrames <-> latency
    config.dataCallback = AudioEngine::c_audio_callback;
    config.pUserData = this;

    ma_device_info* playback_infos = nullptr;
    ma_uint32 playback_count;
    ma_device_info* capture_infos = nullptr;
    ma_uint32 capture_count;
    if (ma_context_get_devices(
            &impl_->context_,
            &playback_infos,
            &playback_count,
            &capture_infos,
            &capture_count
        ) != MA_SUCCESS) {
        return false;
    }
    if (playback_device_index >= 0 && playback_device_index < playback_count) {
        config.playback.pDeviceID = &playback_infos[playback_device_index].id;
    }

    if (capture_device_index >= 0 && capture_device_index < capture_count) {
        config.capture.pDeviceID = &capture_infos[capture_device_index].id;
    }

    if (ma_device_init(&impl_->context_, &config, &impl_->device_) !=
        MA_SUCCESS) {
        return false;
    }

    playback_device_id_ = playback_device_index;
    capture_device_id_ = capture_device_index;

    impl_->is_device_initialized_ = true;
    return ma_device_start(&impl_->device_) == MA_SUCCESS;
}

void AudioEngine::c_audio_callback(
    ma_device* device, void* output, const void* input, ma_uint32 frame_count
) {
    auto* engine = static_cast<AudioEngine*>(device->pUserData);
    engine->process_audio(
        device,
        static_cast<float*>(output),
        static_cast<const float*>(input),
        frame_count
    );
}

void AudioEngine::process_audio(
    ma_device* device,
    float* output,
    const float* input,
    unsigned int frame_count
) {
    float freq = frequency_.load(std::memory_order_relaxed);
    float mute_factor =
        master_mute_.load(std::memory_order_relaxed) ? 0.0f : 1.0f;
    float vol = master_volume_.load(std::memory_order_relaxed);
    // FIXME: Remainder is slow, find a better way
    freq = metronome_->get_beat_count() % 4 == 0 ? freq * 1.2f : freq;
    float phase_incr = (constants::TWO_PI * freq) / constants::SAMPLE_RATE;

    ma_result result;
    ma_uint32 frames_written;
    frames_written = 0;
    while (frames_written < frame_count) {
        void* write_buffer = nullptr;
        ma_uint32 frames_to_write = frame_count - frames_written;

        result = ma_pcm_rb_acquire_write(
            &impl_->rb_, &frames_to_write, &write_buffer
        );
        if (result != MA_SUCCESS) {
            break;
        }
        if (frames_to_write == 0) {
            break;
        }
        // std::cout << frame_count << " " << fc << std::endl;
        ma_copy_pcm_frames(
            write_buffer,
            ma_offset_pcm_frames_const_ptr_f32(
                (const float*)input, frames_written, device->capture.channels
            ),
            frames_to_write,
            device->capture.format,
            device->capture.channels
        );
        result = ma_pcm_rb_commit_write(&impl_->rb_, frames_to_write);
        if (result != MA_SUCCESS) {
            break;
        }
        frames_written += frames_to_write;
        // std::cout << "write r2: " << r2 << std::endl;
    }

    // Saving start of output
    float* output_start = output;
    for (unsigned int i = 0; i < frame_count; ++i) {
        frame_index_++;
        metronome_->update(frame_index_);
        float sample = std::sin(phase_);

        float in_left = input ? *input++ : 0.0f;
        float in_right = input ? *input++ : 0.0f;

        float out_left = 0.0f;
        float out_right = 0.0f;
        if (can_metronome_run_.load(std::memory_order_relaxed) &&
            metronome_->can_beep()) {
            float metronome_volume =
                metronome_volume_.load(std::memory_order_relaxed);
            out_left += sample * metronome_volume;
            out_right += sample * metronome_volume;
        }
        if (can_play_through_) {
            out_left = (out_left + in_left) * 0.5f;
            out_right = (out_right + in_right) * 0.5f;
        }

        if (sample_voice_.frames_) {
            float sample_voice =
                sample_voice_.frames_->at(sample_voice_.index_);
            out_left += sample_voice * 0.5f;
            out_right += sample_voice * 0.5f;
            sample_voice_.index_ += 1;
            if (sample_voice_.index_ == sample_voice_.frames_->size())
                sample_voice_.frames_ = nullptr;
        }

        if (can_record_) {
            tapes_[selected_tape_].write(
                frame_index_, (in_left + in_right) * 0.5f
            );
        }

        float tape_sum_left = 0.0f;
        float tape_sum_right = 0.0f;
        bool has_solo = solo_flags_ > 0;
        for (size_t i = 0; i < constants::TAPE_COUNT; ++i) {
            bool audible = has_solo ? is_tape_solo(i) : !is_tape_mute(i);

            if (!audible)
                continue;

            auto& tape = tapes_[i];
            float v = tape.read(frame_index_) *
                      tape_volumes_[i].load(std::memory_order_relaxed);
            float half_pan =
                tape_pans_[i].load(std::memory_order_relaxed) / 2.0f;
            tape_sum_left += v * (0.5f - half_pan);
            tape_sum_right += v * (0.5f + half_pan);
        }
        // float tape_value = recording_tape_.read(frame_index_);
        out_left = (out_left + tape_sum_left) * 0.5f;
        out_right = (out_right + tape_sum_right) * 0.5f;

        out_left = out_left * vol * mute_factor;
        out_right = out_right * vol * mute_factor;

        *output++ = out_left;
        *output++ = out_right;

        phase_ += phase_incr;
        if (phase_ >= constants::TWO_PI)
            phase_ -= constants::TWO_PI;
    }
    published_frame_index_.store(frame_index_, std::memory_order_relaxed);

    // Writing to disk ring_buffer
    frames_written = 0;
    while (frames_written < frame_count) {
        void* write_buffer = nullptr;
        ma_uint32 frames_to_write = frame_count - frames_written;

        result = ma_pcm_rb_acquire_write(
            &impl_->disk_rb_, &frames_to_write, &write_buffer
        );
        if (result != MA_SUCCESS) {
            break;
        }
        if (frames_to_write == 0) {
            break;
        }
        // std::cout << frame_count << " " << fc << std::endl;
        ma_copy_pcm_frames(
            write_buffer,
            ma_offset_pcm_frames_const_ptr_f32(
                (const float*)output_start,
                frames_written,
                device->capture.channels
            ),
            frames_to_write,
            device->capture.format,
            device->capture.channels
        );
        result = ma_pcm_rb_commit_write(&impl_->disk_rb_, frames_to_write);
        if (result != MA_SUCCESS) {
            break;
        }
        frames_written += frames_to_write;
        // std::cout << "write r2: " << r2 << std::endl;
    }
}

// Default load operation is seq_cst, I think it is fine for this use case
void AudioEngine::toggle_write_disk() {
    can_write_disk_ = !can_write_disk_;

    if (can_write_disk_) {
        // this can also go in Impl
        auto config = ma_encoder_config_init(
            ma_encoding_format_wav, ma_format_f32, 2, constants::SAMPLE_RATE
        );
        std::string file_name = "song_";
        file_name.append(std::to_string(frame_index_)).append(".wav");
        ma_result result =
            ma_encoder_init_file(file_name.c_str(), &config, &impl_->encoder_);
        if (result == MA_SUCCESS)
            impl_->write_task_ = std::thread(&AudioEngine::write_task, this);
        else
            std::cerr << "Couldn't create file" << '\n';
    } else {
        impl_->write_task_.join();
    }
}

void AudioEngine::toggle_play_through() {
    can_play_through_ = !can_play_through_;
}

bool AudioEngine::can_play_through() const { return can_play_through_; }

// When load operation is not used, it is seq_cst load
void AudioEngine::toggle_record() {
    can_record_ = !can_record_;
    if (!can_record_) {
        view_tapes_[selected_tape_] = tapes_[selected_tape_].get_view_copy();
    }
}

bool AudioEngine::can_record() const { return can_record_; }

void AudioEngine::toggle_metronome() {
    can_metronome_run_ = !can_metronome_run_;
}

bool AudioEngine::is_master_mute() const { return master_mute_; }

void AudioEngine::toggle_master_mute() { master_mute_ = !master_mute_; }

void AudioEngine::toggle_mute_tape(size_t id) {
    uint8_t v = 1 << id;
    mute_flags_.fetch_xor(v, std::memory_order_relaxed);
}

bool AudioEngine::is_tape_mute(size_t id) const {
    uint8_t v = 1 << id;
    return (mute_flags_ & v) > 0;
}

void AudioEngine::toggle_solo_tape(size_t id) {
    uint8_t v = 1 << id;
    solo_flags_.fetch_xor(v, std::memory_order_relaxed);
}

bool AudioEngine::is_tape_solo(size_t id) const {
    uint8_t v = 1 << id;
    return (solo_flags_ & v) > 0;
}

float AudioEngine::get_tape_pan(size_t id) const {
    return tape_pans_[id].load(std::memory_order_relaxed);
}

void AudioEngine::set_tape_pan(size_t id, float pan) {
    tape_pans_[id].store(pan, std::memory_order_relaxed);
}

float AudioEngine::get_tape_volume(size_t id) const {
    return tape_volumes_[id].load(std::memory_order_relaxed);
}

void AudioEngine::set_tape_volume(size_t id, float volume) {
    tape_volumes_[id].store(volume, std::memory_order_relaxed);
}

void AudioEngine::clear_tape(size_t id) {
    tapes_[id].clear();
    view_tapes_[id] = tapes_[id].get_view_copy();
}

std::vector<float>& AudioEngine::get_view_tape(size_t id) {
    return view_tapes_[id];
}

void AudioEngine::set_selected_tape(size_t id) {
    if (!can_record_)
        selected_tape_.store(id, std::memory_order_relaxed);
}

// TODO: this should named to id
size_t AudioEngine::get_selected_tape() const {
    return selected_tape_.load(std::memory_order_relaxed);
}

float* AudioEngine::get_scope_buffer() { return scope_buffer_; }