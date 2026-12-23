#include "core/soundbank.hpp"
#include "constants.hpp"
#include "miniaudio.h"
#include <filesystem>
#include <iostream>

Soundbank::Soundbank() {
    ma_decoder_config decoder_config =
        ma_decoder_config_init(ma_format_f32, 1, constants::SAMPLE_RATE);
    uint64_t total_frames = 0;
    for (auto& file : std::filesystem::directory_iterator{
             "/Users/zehre/Documents/Soundbank/TR-808-44.1kHz-16bit"
         }) {
        auto extension = file.path().extension();
        if (extension == ".wav" || extension == ".WAV") {
            ma_decoder decoder;
            ma_result result = ma_decoder_init_file(
                file.path().string().c_str(), &decoder_config, &decoder
            );
            if (result != MA_SUCCESS) {
                std::cerr << "Failed to init decoder " << file.path() << "\n";
                continue;
            }
            ma_uint64 frames_to_read;
            result =
                ma_decoder_get_length_in_pcm_frames(&decoder, &frames_to_read);
            if (result == MA_SUCCESS) {
                // std::cout << "Reading " << frames_to_read << " frames "
                //           << file.path().filename() << "\n";
                ma_uint64 frames_read;
                std::vector<float> frames(frames_to_read);
                result = ma_decoder_read_pcm_frames(
                    &decoder, frames.data(), frames_to_read, &frames_read
                );
                frames.resize(frames_read);
                name_to_sound_[file.path().filename().string()] = frames;
                total_frames += frames_read;
            }
            ma_decoder_uninit(&decoder);
        }
    }

    std::cout << "Total loaded frames in KBs: " << (total_frames * 4) / 1024
              << "\n";
}
